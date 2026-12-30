"""Local acceptance controller. No server, game launch or process-memory writer.

Uses the existing serialized transport and an explicitly sealed lab history.
Requests are single-consumption; a timeout stops delivery rather than retrying.
"""
import argparse,ctypes as C,dataclasses,hashlib,json,os,sys,time,types
from pathlib import Path

from .epic_controlled_transport_candidate import ControlledBlock as SharedControlledBlock
from .epic_save_transport_host_candidate import WindowsSaveTransport
from .received import DeliveryKey,ReceivedItem
from .receipt_set_candidate import ReceiptSet,encode,decode
from .history_command_candidate import encode_history

class ControlledBlock(SharedControlledBlock):
    _fields_=[('setup_stage',C.c_uint32),('setup_detail',C.c_uint32)]

SETUP_STAGES={0:'not entered',1:'one-use admission',2:'header',3:'record count and nonce',
    4:'publication path',5:'setup digest',6:'storage authorization',7:'history allocation',
    8:'exact records',9:'receipt lookup',10:'journal open',11:'save hooks and lifecycle',
    12:'native container snapshot',13:'resume binding',14:'gameplay owner',15:'dispatcher binding',16:'hook publication'}

class OwnerNotReady(RuntimeError):
    """Acknowledged, effect-free deferral; a later user command may try again."""
    pass
def write(path,data):
    with path.open('x',encoding='utf8') as f:
        json.dump(data,f,indent=2);f.flush();os.fsync(f.fileno())

def route_type(exe_size,exe_hash):
    from .route_transport_candidate import WindowsRouteTransport,RoutePolicy
    class EpicRouteTransport(WindowsRouteTransport):
        executable_size=exe_size
        executable_hash=exe_hash.upper()
    return types.SimpleNamespace(WindowsRouteTransport=EpicRouteTransport,RoutePolicy=RoutePolicy)

def make_transport(plan,pid,created,window,payload):
    module=route_type(plan['exe_size'],plan['exe_sha256'])
    selected_block=ControlledBlock
    if plan.get('progression'):
        from .epic_progression import ProgressionBlock
        selected_block=ProgressionBlock
        if plan.get("difficulty"):
            from .epic_progression import ProgressionBlock, EpicDifficultyBlock
            selected_block=EpicDifficultyBlock
    class Transport(module.WindowsRouteTransport):
        block_type=selected_block;message=0x8271;mapping_prefix='KH02APFreshTransport'
        enabled_export='Kh02FreshTransportLiveEnabled';validate_export='Kh02ValidateFreshTransport'
        hook_export='Kh02FreshTransportHook';allowed_commands=(1,2,3,4,5,6,7,10,11,14) if plan.get("traps") else (1,2,3,4,5,6,7,10,11) if plan.get("difficulty") else (1,2,3,4,5,6,10,11) if plan.get("notices") else (1,2,3,4,5,6,11) if plan.get('chests') else ((1,2,3,4,5,6) if plan.get('progression') else (1,2,3,4,5))
        if plan.get("death_link"):allowed_commands=allowed_commands+(15,)
        def _acknowledgement_timeout(self, command):
            # Loading may delay dispatch. Wait on the same read request;
            # a longer wait must never publish a second grant or read.
            return 30 if command == 3 else self.timeout
        def start(self):
            # Validate the ABI locally before creating a game-side mapping/hook.
            if hashlib.sha256(self.dll_path.read_bytes()).hexdigest().upper()!=self.dll_hash.upper():
                raise ValueError('Transport hash changed')
            native=C.WinDLL(str(self.dll_path),use_last_error=True)
            try:
                native.Kh02FreshTransportSize.restype=C.c_uint32
                if native.Kh02FreshTransportSize()!=C.sizeof(selected_block):
                    raise RuntimeError('Transport ABI mismatch')
            finally:
                kernel=C.WinDLL('kernel32',use_last_error=True)
                kernel.FreeLibrary.argtypes=[C.c_void_p];kernel.FreeLibrary.restype=C.c_int
                if not kernel.FreeLibrary(native._handle):raise C.WinError(C.get_last_error())
            super().start()
        def _request(self,command,sequence):
            if command==1:
                self.block.setup_size=len(payload);C.memmove(C.addressof(self.block.setup),payload,len(payload))
            reply=WindowsSaveTransport._serialized_request(self,command,sequence)
            if command==1 and reply is not None:
                self.arm_diagnostic.update(setup_stage=self.block.setup_stage,
                    setup_stage_name=SETUP_STAGES.get(self.block.setup_stage,'unknown'),
                    setup_detail=self.block.setup_detail)
            return reply
    return Transport(Path(plan['transport']),dll_sha256=plan['transport_sha256'],pid=pid,
        creation_time=created,window=window,policy=module.RoutePolicy(owner_cookie=plan['cookie'],generation=1),timeout=10)

