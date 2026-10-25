// Placeholder translation unit.
//
// It keeps the `lw_platform` target buildable while the module has no real
// sources yet. Delete this file once the first real source lands.
//
// Both platform backends use the same `lw::platform` namespace: CMake selects
// exactly one of them per build, so the names never collide.

namespace lw::platform {

const char* moduleName() {
    return "platform-windows";
}

}  // namespace lw::platform
