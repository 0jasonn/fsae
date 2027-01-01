"""Compiler flags that only some source files get, for configure.py and trymatch.py."""

from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent

# The manual viewer with its layout and widget library ntmv::m2d was built with other options than the game: with runtime type
# information (its .data holds the type information and the name of every class beside the vtable), and equal string literals
# of a file are one object.
VIEWER_FLAGS = ["-RTTI on", "-str reuse"]
VIEWER_FILES = {
    "src/engine/arc_resource_accessor.cpp",
    "src/engine/resource_accessor.cpp",
    "src/ui/widget/manual_button.cpp",
    "src/ui/widget/manual_viewer.cpp",
    "src/ui/widget/obj_button.cpp",
    "src/ui/widget/page.cpp",
    "src/ui/widget/page_header_panel.cpp",
    "src/ui/widget/pane.cpp",
    "src/ui/widget/picture.cpp",
    "src/ui/widget/scroll_button.cpp",
    "src/ui/widget/scroll_indicator.cpp",
    "src/ui/widget/texel_picker.cpp",
    "src/ui/widget/text_box.cpp",
    "src/ui/widget/ui_element.cpp",
    "src/ui/widget/ui_panel.cpp",
    "src/ui/widget/ui_static.cpp",
    "src/ui/widget/window.cpp",
}

# The SDK and its C library share equal string literals of a file as well: "rom" of two functions of the ROM archive, "/" in
# FSi_ResolvePath, "2" and "5" in DecNum_TwoExp are one object each.
SDK_FLAGS = ["-str reuse"]


def file_flags(source: str | Path) -> list[str]:
    """Flags added after the common ones (a later flag wins) for a source file, given relative to the root or absolute."""
    path = Path(source)
    if path.is_absolute() and path.is_relative_to(ROOT):
        path = path.relative_to(ROOT)
    if path.as_posix() in VIEWER_FILES:
        return VIEWER_FLAGS
    return SDK_FLAGS if path.as_posix().startswith("src/sdk/") else []
