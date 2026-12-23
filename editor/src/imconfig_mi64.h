// Dear ImGui settings: failed checks are logged (to the config folder) instead of stopping the program.
#pragma once
void mi64_imgui_assert(const char* expr, const char* file, int line);
#define IM_ASSERT(_EXPR) do { if (!(_EXPR)) mi64_imgui_assert(#_EXPR, __FILE__, __LINE__); } while (0)
