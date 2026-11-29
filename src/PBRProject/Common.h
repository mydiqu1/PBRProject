#pragma once
#include <iostream>
#include <deque>
#include <cmath>
#include <map>
#include <string>
#include <fstream>
#include <sstream>
#include <iomanip>
#include <vector>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <ft2build.h>
#include FT_FREETYPE_H
#include <memory>

#define glCheckError() glCheckError_(__FILE__, __LINE__)

namespace FileSystem
{
std::string getPath(const char* path);
}; // namespace FileSystem

namespace Common
{

// 帧率计算
class FPSCounter
{
  public:
    FPSCounter(float interval = 0.5f, size_t historySize = 10); // 构造函数，可指定更新间隔和平滑窗口大小
    void   update();                                            // 每帧调用一次，更新时间和帧数
    float  getFPS() const;                                      // 获取当前帧率（平滑后的值）
    double getFrameTime() const;                                // 获取最后一帧的间隔时间（秒）

  private:
    float calculateAverageFPS() const; // 计算历史帧率的平均值

  private:
    // 时间跟踪变量
    double       lastFrameTime; // 上一帧的时间
    double       frameInterval; // 两帧之间的时间间隔
    unsigned int frameCount;    // 帧数计数器

    // 帧率计算相关
    float       currentFPS;     // 当前帧率
    const float updateInterval; // 帧率更新间隔(秒)
    double      lastUpdateTime; // 上次更新帧率的时间

    // 平滑处理用的历史数据
    std::deque<float> fpsHistory;
    const size_t      maxHistorySize; // 最大历史记录数量
};

class Shader
{
  public:
    Shader(const char* vertexPath, const char* fragmentPath, const char* geometryPath = nullptr);
    Shader(const std::string& vertexPath, const std::string& fragmentPath, const std::string& geometryPath = "");
    void        use();
    static void unuse();
    void        setBool(const std::string& name, bool value) const;
    void        setInt(const std::string& name, int value) const;
    void        setFloat(const std::string& name, float value) const;
    void        setVec2(const std::string& name, const glm::vec2& value) const;
    void        setVec2(const std::string& name, float x, float y) const;
    void        setVec3(const std::string& name, const glm::vec3& value) const;
    void        setVec3(const std::string& name, float x, float y, float z) const;
    void        setVec4(const std::string& name, const glm::vec4& value) const;
    void        setVec4(const std::string& name, float x, float y, float z, float w) const;
    void        setMat2(const std::string& name, const glm::mat2& mat) const;
    void        setMat3(const std::string& name, const glm::mat3& mat) const;
    void        setMat4(const std::string& name, const glm::mat4& mat) const;

  private:
    void checkCompileErrors(unsigned int shader, std::string type);

  public:
    unsigned int m_programID = -1;
};

// 文字渲染
class TextRender
{
  public:
    enum class CoordinateAxis
    {
        LeftBottom2D = 0,
        LeftTop2D
    };

    TextRender(int SCR_WIDTH, int SCR_HEIGHT, unsigned int fontSize, std::string pathFont = "", const CoordinateAxis& coordinateAxis = CoordinateAxis::LeftBottom2D);
    void UpdateText(const std::string& text);
    void UpdateText(const std::string& text, float x, float y, float scale = 1.0f, const glm::vec3& color = glm::vec3(1.0f));
    void SetParam(float x, float y, float scale = 1.0f, const glm::vec3& color = glm::vec3(0.3, 0.7f, 0.9f));

  private:
    void Init(int SCR_WIDTH, int SCR_HEIGHT, unsigned int fontSize, std::string pathFont = "", const CoordinateAxis& coordinateAxis = CoordinateAxis::LeftBottom2D);
    // 2D文字，原点在左下角
    void UpdateTextLeftBottom2D(const std::string& text);
    // 2D文字，原点在左上角
    void UpdateTextLeftTop2D(const std::string& text);

  private:
    CoordinateAxis m_coordinateAxis = CoordinateAxis::LeftBottom2D;
    float          x                = 10;
    float          y                = 10;
    float          scale            = 0.5f;
    glm::vec3      color            = glm::vec3(0.3, 0.7f, 0.9f);
    unsigned int   m_fontSize       = 48;

    std::shared_ptr<Common::Shader> m_textDebugShader;
    const std::string               m_projectSourcePath = PROJECT_SOURCE_DIR;   // 项目源代码地址
    const std::string               m_resourcePath      = PROJECT_RESOURCE_DIR; // 项目资源地址
    std::string                     m_path_font         = m_resourcePath + "/fonts/Antonio-Bold.ttf";
    struct Character
    {
        unsigned int TextureID; // ID handle of the glyph texture
        glm::ivec2   Size;      // Size of glyph
        glm::ivec2   Bearing;   // Offset from baseline to left/top of glyph
        unsigned int Advance;   // Horizontal offset to advance to next glyph
    };
    std::map<GLchar, Character> Characters;
    unsigned int                VAO, VBO;
};

class DebugManage
{
  public:
    DebugManage(int SCR_WIDTH, int SCR_HEIGHT);
    // 开启调试模式
    static void StartDebugOutput();
    static void StopDebugOutput();
    // 发送调试信息
    static void SendMessage(const std::string& msg);
    // 检查OpenGL的错误信息
    static GLenum CheckGLError(const char* file, int line);
    void          StartShowTextDebug();
    void          UpdateDebugTextInfo();

  private:
    void                 Init();
    static void APIENTRY glDebugOutput(GLenum source, GLenum type, unsigned int id, GLenum severity,
                                       GLsizei length, const char* message, const void* userParam);

  private:
    int                                 SCR_WIDTH  = 0;
    int                                 SCR_HEIGHT = 0;
    std::shared_ptr<Common::TextRender> m_textDebug;
    FPSCounter                          fPSCounter;
    bool                                m_isStartShowTextDebug = false;
};

// 以实例化方式把存储在VAO中的数据批量发给Shader设置的Mat4。如layout (location = 3) in mat4 aInstanceMatrix;
void SetupMat4AttributeInstan(unsigned int VAO, unsigned int location, unsigned int buffer, int stride = sizeof(glm::mat4), int offset = 0);

// 打印空格 打印换行符
template <typename T>
void Print(const T& data, const bool pNewline = true)
{
    std::cout << data;
    if (pNewline)
    {
        std::cout << std::endl;
    }
    else
    {
        std::cout << " ";
    }
}

template <typename T>
void Print(const std::vector<T>& vec, const int numCol = 0)
{
    std::cout << "------------" << std::endl;
    for (auto index = 0; index < vec.size(); ++index)
    {
        std::cout << vec[index] << " ";
        if (numCol && ((index + 1) % numCol == 0))
        {
            std::cout << std::endl;
        }
    }
    std::cout << std::endl
              << "------------" << std::endl;
}

template <typename T>
void Print(const std::vector<T>& vec, const unsigned int numCol = 0)
{
    std::cout << "------------" << std::endl;
    for (auto index = 0; index < vec.size(); ++index)
    {
        std::cout << vec[index] << " ";
        if (numCol && ((index + 1) % numCol == 0))
        {
            std::cout << std::endl;
        }
    }
    std::cout << std::endl
              << "------------" << std::endl;
}

void PrintVec2(const std::vector<glm::vec2>& vec);
void PrintVec3(const std::vector<glm::vec3>& vec);

}; // namespace Common
