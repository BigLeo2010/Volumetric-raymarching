#include "GUI.h"
#include <string>

glm::vec2 GUI::resolution = glm::vec2(1920, 1080);

float GUI::isoMin = 0.2f;
float GUI::isoMax = 1.0f;

float GUI::negClipX = -2.0f;
float GUI::negClipY = -2.0f;
float GUI::negClipZ = -2.0f;
float GUI::clipX = 2.0f;
float GUI::clipY = 2.0f;
float GUI::clipZ = 2.0f;

bool GUI::smoothing = false;
bool GUI::use_dvr = false;
bool GUI::optimize_in_mov = true;
bool GUI::high_quality = false;
float GUI::cameraSensitivity = 0.5f;

ImGradient GUI::gradient;
ImGradientMark* GUI::draggingMark = nullptr;
ImGradientMark* GUI::selectedMark = nullptr;
unsigned int GUI::colorID = 0;

void change_window_size(GLFWwindow* window, int width, int height) {
    GLFWmonitor* monitor = glfwGetPrimaryMonitor();
    if (monitor) {
        const GLFWvidmode* mode = glfwGetVideoMode(monitor);
        if (mode && (width >= mode->width || height >= mode->height)) {
            glfwMaximizeWindow(window);
            return;
        }
    }

    if (glfwGetWindowAttrib(window, GLFW_MAXIMIZED)) {
        glfwRestoreWindow(window);
    }

    glfwSetWindowSize(window, width, height);

    if (monitor) {
        int monitor_x, monitor_y, monitor_width, monitor_height;
        glfwGetMonitorWorkarea(monitor, &monitor_x, &monitor_y, &monitor_width, &monitor_height);

        int frame_left, frame_top, frame_right, frame_bottom;
        glfwGetWindowFrameSize(window, &frame_left, &frame_top, &frame_right, &frame_bottom);

        int full_window_width = width + frame_left + frame_right;
        int full_window_height = height + frame_top + frame_bottom;

        int new_x = monitor_x + (monitor_width - full_window_width) / 2;
        int new_y = monitor_y + (monitor_height - full_window_height) / 2;

        glfwSetWindowPos(window, new_x, new_y);
    }
}


GUI::GUI() {}

void framebuffer_size_callback(GLFWwindow* window, int width, int height) {
    if (width > 0 && height > 0) {
        glViewport(0, 0, width, height);
    }
}

void GUI::InitGUI(GLFWwindow* window) {
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();

    io = &ImGui::GetIO();

    io->ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    io->Fonts->AddFontFromFileTTF("fonts/Philosopher-Regular.ttf", 18.0f, nullptr, io->Fonts->GetGlyphRangesCyrillic());

    ImGui::StyleColorsDark();

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330");

    windowGUI = window;
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    glGenTextures(1, &colorID);
    glBindTexture(GL_TEXTURE_1D, colorID);
    glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_1D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    UpdateTransferFunctionTexture();
}

void GUI::UpdateTransferFunctionTexture() {
    float data[256 * 4];
    for (int i = 0; i < 256; ++i) {
        gradient.getColorAt(i / 255.0f, &data[i * 4]);
    }

    glBindTexture(GL_TEXTURE_1D, colorID);
    glTexImage1D(GL_TEXTURE_1D, 0, GL_RGBA32F, 256, 0, GL_RGBA, GL_FLOAT, data);
}

void GUI::UIInputs() {
    if (!windowGUI || !io) return;

    bool isRightMouseDown = (glfwGetMouseButton(windowGUI, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS);

    if (!isRightMouseDown)
    {
        glfwSetInputMode(windowGUI, GLFW_CURSOR, GLFW_CURSOR_NORMAL);
        io->ConfigFlags &= ~ImGuiConfigFlags_NoMouse;
    }
    else
    {
        glfwSetInputMode(windowGUI, GLFW_CURSOR, GLFW_CURSOR_DISABLED);
        io->ConfigFlags |= ImGuiConfigFlags_NoMouse;
    }
}

void GUI::UniformValues(Shader& shader) {
    if (change_size) {
        shader.SetVec2("u_resolution", resolution.x, resolution.y);
        change_size = false;
    }
    shader.SetFloat("isoMax", isoMax);
    shader.SetFloat("isoMin", isoMin);
    shader.SetFloat("negClipX", negClipX);
    shader.SetFloat("negClipY", negClipY);
    shader.SetFloat("negClipZ", negClipZ);
    shader.SetFloat("clipX", clipX);
    shader.SetFloat("clipY", clipY);
    shader.SetFloat("clipZ", clipZ);
    shader.SetBool("STBNsmooth", smoothing);
    shader.SetBool("use_dvr", use_dvr);
    shader.SetBool("optimize_in_mov", optimize_in_mov);
    shader.SetBool("high_quality", high_quality);

    glActiveTexture(GL_TEXTURE5);
    glBindTexture(GL_TEXTURE_1D, colorID);
    shader.SetInt("colorRamp", 5);
}

void GUI::CreateGUI(double fps, Texture& noise3DTexture, bool& canRotate, GLFWwindow* window) {
    ImGui_ImplOpenGL3_NewFrame();
    ImGui_ImplGlfw_NewFrame();
    ImGui::NewFrame();

    ImGuiViewport* viewport = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(viewport->WorkPos, ImGuiCond_Always);
    ImGui::SetNextWindowSize(ImVec2(400.0f, viewport->WorkSize.y), ImGuiCond_Once);
    ImGui::SetNextWindowSizeConstraints(
        ImVec2(10.0f, viewport->WorkSize.y),
        ImVec2(800.0f, viewport->WorkSize.y)
    );

    ImGuiWindowFlags window_flags = ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse;

    {
        ImGui::Begin("Настройки");

        std::string fpsTitle = "FPS: " + std::to_string(int(fps));
        ImGui::Text("%s", fpsTitle.c_str());

        ImGui::InputFloat2("Разрешение", &resolution.x);
        if (ImGui::Button("Сменить разрешение", ImVec2(200, 25))) {
            change_window_size(window, resolution.x, resolution.y);
            change_size = true;
        }

        ImGui::Text("Плотность:");
        ImGui::SliderFloat("Мин. плотность", &isoMin, 0.0f, 1.0f);
        ImGui::SliderFloat("Макс. плотность", &isoMax, 0.0f, 1.0f);

        ImGui::Text("Отрисовка:");
        ImGui::Checkbox("STBN", &smoothing);
        ImGui::Checkbox("Полупрозрачность", &use_dvr);
        ImGui::Checkbox("Оптимизация при движении камеры", &optimize_in_mov);
        ImGui::Checkbox("Высокое качество", &high_quality);

        ImGui::Text("Срез по осям:");
        ImGui::SliderFloat("Ось -X", &negClipX, -2.0f, 2.0f);
        ImGui::SliderFloat("Ось -Y", &negClipY, -2.0f, 2.0f);
        ImGui::SliderFloat("Ось -Z", &negClipZ, -2.0f, 2.0f);
        ImGui::SliderFloat("Ось X", &clipX, -2.0f, 2.0f);
        ImGui::SliderFloat("Ось Y", &clipY, -2.0f, 2.0f);
        ImGui::SliderFloat("Ось Z", &clipZ, -2.0f, 2.0f);

        ImGui::Text("Управление:");
        ImGui::Checkbox("Вращение", &canRotate);
        ImGui::SliderFloat("Чувствительность", &cameraSensitivity, 0, 2);

        ImGui::Separator();
        ImGui::Text("Цветовая палитра:");
        if (ImGui::GradientEditor(&gradient, draggingMark, selectedMark)) {
            UpdateTransferFunctionTexture();
        }

        ImGui::End();
    }
}

void GUI::Render() {
    ImGui::Render();
    ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
}

GUI::~GUI() {
    if (colorID != 0) {
        glDeleteTextures(1, &colorID);
    }

    if (windowGUI) {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
    }
}
