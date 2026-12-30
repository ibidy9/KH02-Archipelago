#ifndef KH02_EGS_SEED_CONFIG_H
#define KH02_EGS_SEED_CONFIG_H
/* Versioned word in the hashed setup header. Values mirror the AP option enums. */
static int egs_valid_seed_config(unsigned word) {
    return (word & ~2047u)==0x45470000u && ((word>>3)&3u)<3u && ((word>>5)&7u)<5u && ((word>>9)&3u)<3u;
}
#endif
