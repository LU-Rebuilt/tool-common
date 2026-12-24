# tool-common

Shared GUI libraries for LU-Rebuilt tools.

> **Note:** This project was developed with significant AI assistance (Claude by Anthropic). All code has been reviewed and validated by the project maintainer, but AI-generated code may contain subtle issues. Contributions and reviews are welcome.

Part of the [LU-Rebuilt](https://github.com/LU-Rebuilt) project.

## Libraries

| Library | Description | Dependencies |
|---------|-------------|--------------|
| **qt_common** | Qt6 file browser widget, and the Appearance menu (follow system, light or dark) | Qt6::Widgets |
| **lu_widgets** | LDF config table editor, float and Vec3/Quat editors | Qt6::Widgets, lu_assets |
| **gl_viewport** | OpenGL 3D viewport with orbit camera, ray picking, mesh rendering | Qt6, OpenGL |

## Usage

### Via FetchContent

```cmake
FetchContent_Declare(tool_common
    GIT_REPOSITORY https://github.com/LU-Rebuilt/tool-common.git
    GIT_TAG main
)
FetchContent_MakeAvailable(tool_common)

# File browser widget only:
target_link_libraries(your_tool PRIVATE qt_common)

# LDF table and Vec3/Quat editors (requires lu_assets):
target_link_libraries(your_tool PRIVATE lu_widgets)

# 3D viewport with orbit camera and mesh rendering:
target_link_libraries(your_tool PRIVATE gl_viewport qt_common)
```

## License and credit

Copyright (C) 2026 [the LU-Rebuilt contributors](https://github.com/LU-Rebuilt). Free software under the [GNU Affero General Public License, version 3](LICENSE): use it, change it and pass it on, but keep the copyright line and the license, say what you changed, and offer the source code, also to people who only use it over a network. Programs that use it have to be under a license that fits the AGPL v3, with their source open.

You do not have to name us anywhere else. If you would like to:

> Uses [tool-common](https://github.com/LU-Rebuilt/tool-common) by the LU-Rebuilt contributors

LEGO and LEGO Universe are trademarks of the LEGO Group. This project is not affiliated with or endorsed by the LEGO Group, NetDevil or Gazillion Entertainment. The game's own files are not covered by this license.
