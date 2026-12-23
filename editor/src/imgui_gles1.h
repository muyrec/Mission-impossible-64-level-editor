#pragma once
struct ImDrawData;
bool ImGui_ImplGLES1_Init();
void ImGui_ImplGLES1_Shutdown();
void ImGui_ImplGLES1_NewFrame();
void ImGui_ImplGLES1_RenderDrawData(ImDrawData* dd);
