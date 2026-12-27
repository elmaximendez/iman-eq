#pragma once
#include <juce_opengl/juce_opengl.h>
#include <juce_gui_basics/juce_gui_basics.h>

// Metal líquido: la silueta es la curva del ecualizador y el cromo refleja un estudio con luces y el fondo rojo.
class Metal : public juce::OpenGLRenderer {
public:
    static constexpr int kPts = 768, kRows = 9;
    struct Frame { std::array<float, kPts * kRows> curve {}; juce::Image note; bool noteChanged = false; float noteAlpha = 1, time = 0, floor = .2f, grid = 1; juce::Rectangle<float> noteArea, glass; };
    juce::OpenGLContext context;
    std::atomic<bool> ready { false };
    Frame next; juce::CriticalSection lock;

    void newOpenGLContextCreated() override;
    void renderOpenGL() override;
    void openGLContextClosing() override;
    std::atomic<int> width { 1 }, height { 1 };
private:
    std::unique_ptr<juce::OpenGLShaderProgram> program;
    juce::OpenGLTexture note; GLuint curveTex = 0, vao = 0; Frame now;
};
