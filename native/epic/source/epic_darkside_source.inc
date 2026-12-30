static int darkside_source_v144(uint64_t context) {
    uint64_t root = 0, instance = 0, current = 0, table = 0;
    char map[32];
    return context && !(context & 7) && read_local(NULL, game.base + 0x47de250, &root, 8) && root &&
           read_local(NULL, root + 0x230, &instance, 8) && instance &&
           read_local(NULL, instance + 0x50, &current, 8) && current == context &&
           read_local(NULL, context, &table, 8) && table == game.base + 0x36bf228 &&
           read_local(NULL, context + 0x384c, map, sizeof(map)) &&
           !memcmp(map, "/Game/Levels/dw/dw_08/dw_08", 26);
}

