static int menu_castle_ready161(uint64_t owner) {
    static const unsigned char prefix[] = {0x8b, 0x81, 0x48, 0x03, 0, 0, 0xd1, 0xe8, 0x24, 1, 0xc3};
    uint64_t vt, fn;
    uint32_t story, flags;
    char map[32];
    unsigned char bytes[sizeof(prefix)];
    return read_local(NULL, owner, &vt, 8) && vt == game.base + 0x36bf228 &&
           read_local(NULL, vt + 0x270, &fn, 8) && fn == game.base + 0x44f300 &&
           read_local(NULL, fn, bytes, sizeof(bytes)) && !memcmp(bytes, prefix, sizeof(bytes)) &&
           read_local(NULL, owner + 0x3338, &story, 4) && story == 110 &&
           read_local(NULL, owner + 0x384c, map, 32) &&
           !memcmp(map, "/Game/Levels/dw/dw_02/dw_02", 26) &&
           read_local(NULL, owner + 0x348, &flags, 4) && !(flags & 2);
}

