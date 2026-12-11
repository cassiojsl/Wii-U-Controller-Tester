#include "platform/system_language.hpp"
#include <coreinit/userconfig.h>

uint32_t systemLanguageCode() {
    uint32_t code = 1;  // English
    UCHandle h = UCOpen();
    if (h < 0) return code;

    UCSysConfig cfg{};
    __builtin_strcpy(cfg.name, "cafe.language");
    cfg.dataType = UC_DATATYPE_UNSIGNED_INT;
    cfg.dataSize = sizeof(code);
    cfg.data = &code;
    if (UCReadSysConfig(h, 1, &cfg) != UC_ERROR_OK) code = 1;

    UCClose(h);
    return code;
}
