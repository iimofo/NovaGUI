file(READ "${INPUT}" font_hex HEX)
string(REGEX REPLACE "([0-9a-f][0-9a-f])" "0x\\1," font_bytes "${font_hex}")
# Split at 16-byte boundaries to keep generated source lines portable.
string(REPEAT "....." 16 line_pattern)
string(REGEX REPLACE "(${line_pattern})" "\\1\n" font_bytes "${font_bytes}")
file(WRITE "${OUTPUT}" "#include <cstddef>\nnamespace tinygui::detail {\nextern const unsigned char fallbackFont[] = {\n${font_bytes}\n};\nextern const std::size_t fallbackFontSize = sizeof fallbackFont;\n}\n")
