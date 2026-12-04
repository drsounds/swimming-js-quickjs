# swimming-js-quickjs

`js::createQuickJsEngine()`, built on quickjs-ng.

Part of [swimming](https://github.com/drsounds/swimming), where it is a git submodule and is normally built.

## Package

`ports/swimming-js-quickjs` is a vcpkg overlay port that builds this checkout. Dependencies: `swimming-js`, `quickjs-ng`.
Other Swimming and Shore packages come from the overlay ports of their repositories.

```cmake
find_package(swimming-js-quickjs CONFIG REQUIRED)
target_link_libraries(your_app PRIVATE swimming-js-quickjs::swimming-js-quickjs)
```
