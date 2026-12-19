file(READ "${FGUI_HLSL_FILE}" FGUI_HLSL_SOURCE)
file(WRITE "${FGUI_HLSL_HPP}" "static const char kShader[] = R\"(\n${FGUI_HLSL_SOURCE}\n)\";\n")
