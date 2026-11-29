#include "Common.h"

namespace FileSystem
{
std::string getPath(const char* path)
{
    static std::string basePath = PROJECT_RESOURCE_DIR;
    return (basePath + "/" + path);
} // namespace FileSystem
}; // namespace FileSystem

// Custom implementation of the LookAt function
glm::mat4 calculate_lookAt_matrix(glm::vec3 position, glm::vec3 target, glm::vec3 worldUp)
{
    // 1. Position = known
    // 2. Calculate cameraDirection
    glm::vec3 zaxis = glm::normalize(position - target);
    // 3. Get positive right axis vector
    glm::vec3 xaxis = glm::normalize(glm::cross(glm::normalize(worldUp), zaxis));
    // 4. Calculate camera up vector
    glm::vec3 yaxis = glm::cross(zaxis, xaxis);

    // Create translation and rotation matrix
    // In glm we access elements as mat[col][row] due to column-major layout
    glm::mat4 translation = glm::mat4(1.0f); // Identity matrix by default
    translation[3][0]     = -position.x;     // Fourth column, first row
    translation[3][1]     = -position.y;
    translation[3][2]     = -position.z;
    glm::mat4 rotation    = glm::mat4(1.0f);
    rotation[0][0]        = xaxis.x; // First column, first row
    rotation[1][0]        = xaxis.y;
    rotation[2][0]        = xaxis.z;
    rotation[0][1]        = yaxis.x; // First column, second row
    rotation[1][1]        = yaxis.y;
    rotation[2][1]        = yaxis.z;
    rotation[0][2]        = zaxis.x; // First column, third row
    rotation[1][2]        = zaxis.y;
    rotation[2][2]        = zaxis.z;
    // Return lookAt matrix as combination of translation and rotation matrix
    return rotation * translation; // Remember to read from right to left (first translation then rotation)
}

namespace Common
{

// 构造函数，可指定更新间隔和平滑窗口大小
FPSCounter::FPSCounter(float interval, size_t historySize)
    : updateInterval(interval),
      maxHistorySize(historySize),
      currentFPS(0.0f),
      frameCount(0),
      lastFrameTime(0.0),
      frameInterval(0.0),
      lastUpdateTime(0.0) {}

// 每帧调用一次，更新时间和帧数
void FPSCounter::update()
{
    // 获取当前时间
    double currentTime = glfwGetTime();

    // 计算帧间隔时间
    frameInterval = currentTime - lastFrameTime;
    lastFrameTime = currentTime;

    // 累加帧数
    frameCount++;

    // 检查是否需要更新帧率
    if (currentTime - lastUpdateTime >= updateInterval)
    {
        // 计算当前时间段内的帧率
        float newFPS = static_cast<float>(frameCount) / (currentTime - lastUpdateTime);

        // 加入历史记录
        fpsHistory.push_back(newFPS);
        if (fpsHistory.size() > maxHistorySize)
        {
            fpsHistory.pop_front();
        }

        // 计算历史平均值作为当前帧率（平滑处理）
        currentFPS = calculateAverageFPS();

        // 重置计数器和时间
        frameCount     = 0;
        lastUpdateTime = currentTime;
    }
}

// 获取当前帧率（平滑后的值）
float FPSCounter::getFPS() const
{
    return currentFPS;
}

// 获取最后一帧的间隔时间（秒）
double FPSCounter::getFrameTime() const
{
    return frameInterval;
}

// 计算历史帧率的平均值
float FPSCounter::calculateAverageFPS() const
{
    if (fpsHistory.empty())
        return 0.0f;

    float sum = 0.0f;
    for (float fps : fpsHistory)
    {
        sum += fps;
    }
    return sum / static_cast<float>(fpsHistory.size());
}

Shader::Shader(const std::string& vertexPath, const std::string& fragmentPath, const std::string& geometryPath)
    : Shader(
          vertexPath.c_str(),
          fragmentPath.c_str(),
          geometryPath.empty() ? nullptr : geometryPath.c_str())
{
}

Shader::Shader(const char* vertexPath, const char* fragmentPath, const char* geometryPath)
{
    // 1. retrieve the vertex/fragment source code from filePath
    std::string   vertexCode;
    std::string   fragmentCode;
    std::string   geometryCode;
    std::ifstream vShaderFile;
    std::ifstream fShaderFile;
    std::ifstream gShaderFile;
    // ensure ifstream objects can throw exceptions:
    vShaderFile.exceptions(std::ifstream::failbit | std::ifstream::badbit);
    fShaderFile.exceptions(std::ifstream::failbit | std::ifstream::badbit);
    gShaderFile.exceptions(std::ifstream::failbit | std::ifstream::badbit);
    try
    {
        std::cout << "---Load Shader----------------" << std::endl;
        std::cout << "Path:" << vertexPath << std::endl;
        // open files
        vShaderFile.open(vertexPath);
        fShaderFile.open(fragmentPath);
        std::stringstream vShaderStream, fShaderStream;
        // read file's buffer contents into streams
        vShaderStream << vShaderFile.rdbuf();
        fShaderStream << fShaderFile.rdbuf();
        // close file handlers
        vShaderFile.close();
        fShaderFile.close();
        // convert stream into string
        vertexCode   = vShaderStream.str();
        fragmentCode = fShaderStream.str();
        // if geometry shader path is present, also load a geometry shader
        if (geometryPath != nullptr)
        {
            gShaderFile.open(geometryPath);
            std::stringstream gShaderStream;
            gShaderStream << gShaderFile.rdbuf();
            gShaderFile.close();
            geometryCode = gShaderStream.str();
        }
    }
    catch (std::ifstream::failure& e)
    {
        std::cout << "ERROR::SHADER::FILE_NOT_SUCCESSFULLY_READ: " << e.what() << std::endl;
    }
    const char* vShaderCode = vertexCode.c_str();
    const char* fShaderCode = fragmentCode.c_str();
    // 2. compile shaders
    unsigned int vertex, fragment;
    // vertex shader
    vertex = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vertex, 1, &vShaderCode, NULL);
    glCompileShader(vertex);
    checkCompileErrors(vertex, "VERTEX");
    // fragment Shader
    fragment = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fragment, 1, &fShaderCode, NULL);
    glCompileShader(fragment);
    checkCompileErrors(fragment, "FRAGMENT");
    // if geometry shader is given, compile geometry shader
    unsigned int geometry;
    if (geometryPath != nullptr)
    {
        const char* gShaderCode = geometryCode.c_str();
        geometry                = glCreateShader(GL_GEOMETRY_SHADER);
        glShaderSource(geometry, 1, &gShaderCode, NULL);
        glCompileShader(geometry);
        checkCompileErrors(geometry, "GEOMETRY");
    }
    // shader Program
    m_programID = glCreateProgram();
    glAttachShader(m_programID, vertex);
    glAttachShader(m_programID, fragment);
    if (geometryPath != nullptr)
        glAttachShader(m_programID, geometry);
    glLinkProgram(m_programID);
    checkCompileErrors(m_programID, "PROGRAM");
    // delete the shaders as they're linked into our program now and no longer necessary
    glDeleteShader(vertex);
    glDeleteShader(fragment);
    if (geometryPath != nullptr)
        glDeleteShader(geometry);
    std::cout << "---End----------------" << std::endl;
}

void Shader::use()
{
    glUseProgram(m_programID);
}

// 解绑当前活跃的着色器程序
void Shader::unuse()
{
    glUseProgram(0);
}

void Shader::setBool(const std::string& name, bool value) const
{
    glUniform1i(glGetUniformLocation(m_programID, name.c_str()), (int)value);
}

void Shader::setInt(const std::string& name, int value) const
{
    glUniform1i(glGetUniformLocation(m_programID, name.c_str()), value);
}

void Shader::setFloat(const std::string& name, float value) const
{
    glUniform1f(glGetUniformLocation(m_programID, name.c_str()), value);
}

void Shader::setVec2(const std::string& name, const glm::vec2& value) const
{
    glUniform2fv(glGetUniformLocation(m_programID, name.c_str()), 1, &value[0]);
}
void Shader::setVec2(const std::string& name, float x, float y) const
{
    glUniform2f(glGetUniformLocation(m_programID, name.c_str()), x, y);
}

void Shader::setVec3(const std::string& name, const glm::vec3& value) const
{
    glUniform3fv(glGetUniformLocation(m_programID, name.c_str()), 1, &value[0]);
}

void Shader::setVec3(const std::string& name, float x, float y, float z) const
{
    glUniform3f(glGetUniformLocation(m_programID, name.c_str()), x, y, z);
}

void Shader::setVec4(const std::string& name, const glm::vec4& value) const
{
    glUniform4fv(glGetUniformLocation(m_programID, name.c_str()), 1, &value[0]);
}

void Shader::setVec4(const std::string& name, float x, float y, float z, float w) const
{
    glUniform4f(glGetUniformLocation(m_programID, name.c_str()), x, y, z, w);
}

void Shader::setMat2(const std::string& name, const glm::mat2& mat) const
{
    glUniformMatrix2fv(glGetUniformLocation(m_programID, name.c_str()), 1, GL_FALSE, &mat[0][0]);
}

void Shader::setMat3(const std::string& name, const glm::mat3& mat) const
{
    glUniformMatrix3fv(glGetUniformLocation(m_programID, name.c_str()), 1, GL_FALSE, &mat[0][0]);
}

void Shader::setMat4(const std::string& name, const glm::mat4& mat) const
{
    glUniformMatrix4fv(glGetUniformLocation(m_programID, name.c_str()), 1, GL_FALSE, &mat[0][0]);
}

void Shader::checkCompileErrors(unsigned int shader, std::string type)
{
    int  success;
    char infoLog[1024];
    if (type != "PROGRAM")
    {
        glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
        if (!success)
        {
            glGetShaderInfoLog(shader, 1024, NULL, infoLog);
            std::cout << "ERROR::SHADER_COMPILATION_ERROR of type: " << type << "\n"
                      << infoLog << "\n -- --------------------------------------------------- -- " << std::endl;
        }
    }
    else
    {
        glGetProgramiv(shader, GL_LINK_STATUS, &success);
        if (!success)
        {
            glGetProgramInfoLog(shader, 1024, NULL, infoLog);
            std::cout << "ERROR::PROGRAM_LINKING_ERROR of type: " << type << "\n"
                      << infoLog << "\n -- --------------------------------------------------- -- " << std::endl;
        }
    }
}

void SetupMat4AttributeInstan(unsigned int VAO, unsigned int location, unsigned int buffer, int stride, int offset)
{
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, buffer);

    std::size_t vec4Size = sizeof(glm::vec4);
    for (int i = 0; i < 4; i++)
    {
        glEnableVertexAttribArray(location + i);
        glVertexAttribPointer(location + i, 4, GL_FLOAT, GL_FALSE, stride, (void*)(offset + i * vec4Size));
        glVertexAttribDivisor(location + i, 1);
    }

    glBindVertexArray(0);
}

void PrintVec2(const std::vector<glm::vec2>& vec)
{
    std::cout << "------------" << std::endl;
    for (glm::vec2 num : vec)
    {
        std::cout << num.x << " " << num.y << " " << std::endl;
    }
    std::cout << "------------" << std::endl;
}

void PrintVec3(const std::vector<glm::vec3>& vec)
{
    std::cout << "------------" << std::endl;
    for (glm::vec3 num : vec)
    {
        std::cout << num.x << " " << num.y << " " << num.z << std::endl;
    }
    std::cout << "------------" << std::endl;
}

void DebugManage::Init()
{
}

void APIENTRY DebugManage::glDebugOutput(GLenum source, GLenum type, unsigned int id, GLenum severity,
                                         GLsizei length, const char* message, const void* userParam)
{
    // ignore non-significant error/warning codes
    if (id == 131169 || id == 131185 || id == 131218 || id == 131204)
        return;

    std::cout << "---------------" << std::endl;
    std::cout << "Debug message (" << id << "): " << message << std::endl;

    switch (source)
    {
    case GL_DEBUG_SOURCE_API:
        std::cout << "Source: API";
        break;
    case GL_DEBUG_SOURCE_WINDOW_SYSTEM:
        std::cout << "Source: Window System";
        break;
    case GL_DEBUG_SOURCE_SHADER_COMPILER:
        std::cout << "Source: Shader Compiler";
        break;
    case GL_DEBUG_SOURCE_THIRD_PARTY:
        std::cout << "Source: Third Party";
        break;
    case GL_DEBUG_SOURCE_APPLICATION:
        std::cout << "Source: Application";
        break;
    case GL_DEBUG_SOURCE_OTHER:
        std::cout << "Source: Other";
        break;
    }
    std::cout << std::endl;

    switch (type)
    {
    case GL_DEBUG_TYPE_ERROR:
        std::cout << "Type: Error";
        break;
    case GL_DEBUG_TYPE_DEPRECATED_BEHAVIOR:
        std::cout << "Type: Deprecated Behaviour";
        break;
    case GL_DEBUG_TYPE_UNDEFINED_BEHAVIOR:
        std::cout << "Type: Undefined Behaviour";
        break;
    case GL_DEBUG_TYPE_PORTABILITY:
        std::cout << "Type: Portability";
        break;
    case GL_DEBUG_TYPE_PERFORMANCE:
        std::cout << "Type: Performance";
        break;
    case GL_DEBUG_TYPE_MARKER:
        std::cout << "Type: Marker";
        break;
    case GL_DEBUG_TYPE_PUSH_GROUP:
        std::cout << "Type: Push Group";
        break;
    case GL_DEBUG_TYPE_POP_GROUP:
        std::cout << "Type: Pop Group";
        break;
    case GL_DEBUG_TYPE_OTHER:
        std::cout << "Type: Other";
        break;
    }
    std::cout << std::endl;

    switch (severity)
    {
    case GL_DEBUG_SEVERITY_HIGH:
        std::cout << "Severity: high";
        break;
    case GL_DEBUG_SEVERITY_MEDIUM:
        std::cout << "Severity: medium";
        break;
    case GL_DEBUG_SEVERITY_LOW:
        std::cout << "Severity: low";
        break;
    case GL_DEBUG_SEVERITY_NOTIFICATION:
        std::cout << "Severity: notification";
        break;
    }
    std::cout << std::endl;
    std::cout << std::endl;
}

DebugManage::DebugManage(int SCR_WIDTH, int SCR_HEIGHT)
    : SCR_WIDTH(SCR_WIDTH), SCR_HEIGHT(SCR_HEIGHT)
{
    Init();
}

void DebugManage::StartDebugOutput()
{
    // enable OpenGL debug context if context allows for debug context
    int flags = 0;
    glGetIntegerv(GL_CONTEXT_FLAGS, &flags);
    if (flags & GL_CONTEXT_FLAG_DEBUG_BIT)
    {
        glEnable(GL_DEBUG_OUTPUT);
        glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS); // makes sure errors are displayed synchronously
        glDebugMessageCallback(glDebugOutput, nullptr);
        glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DONT_CARE, 0, nullptr, GL_TRUE);
    }
}

void DebugManage::StopDebugOutput()
{
    int flags = 0;
    glGetIntegerv(GL_CONTEXT_FLAGS, &flags);
    if (flags & GL_CONTEXT_FLAG_DEBUG_BIT)
    {
        glDisable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
        glDisable(GL_DEBUG_OUTPUT);
        glDebugMessageCallback(nullptr, nullptr);
    }
}

// 发送调试信息
void DebugManage::SendMessage(const std::string& msg)
{
    glDebugMessageInsert(GL_DEBUG_SOURCE_APPLICATION, GL_DEBUG_TYPE_ERROR, 0,
                         GL_DEBUG_SEVERITY_MEDIUM, -1, msg.c_str());
}

void DebugManage::StartShowTextDebug()
{
    m_textDebug            = std::make_shared<Common::TextRender>(SCR_WIDTH, SCR_HEIGHT, 48);
    m_isStartShowTextDebug = true;
}

void DebugManage::UpdateDebugTextInfo()
{
    if (!m_isStartShowTextDebug)
    {
        return;
    }
    fPSCounter.update();
    auto              fPS = fPSCounter.getFPS();
    std::stringstream ss;
    ss << std::fixed << std::setprecision(0) << fPS;
    std::string strFPS = ss.str();
    m_textDebug->UpdateText("FPS:" + strFPS);
}

GLenum DebugManage::CheckGLError(const char* file, int line)
{
    GLenum errorCode;
    while ((errorCode = glGetError()) != GL_NO_ERROR)
    {
        std::string error;
        switch (errorCode)
        {
        case GL_INVALID_ENUM:
            error = "INVALID_ENUM";
            break;
        case GL_INVALID_VALUE:
            error = "INVALID_VALUE";
            break;
        case GL_INVALID_OPERATION:
            error = "INVALID_OPERATION";
            break;
        case GL_STACK_OVERFLOW:
            error = "STACK_OVERFLOW";
            break;
        case GL_STACK_UNDERFLOW:
            error = "STACK_UNDERFLOW";
            break;
        case GL_OUT_OF_MEMORY:
            error = "OUT_OF_MEMORY";
            break;
        case GL_INVALID_FRAMEBUFFER_OPERATION:
            error = "INVALID_FRAMEBUFFER_OPERATION";
            break;
        }
        std::cout << error << " | " << file << " (" << line << ")" << std::endl;
    }
    return errorCode;
}

void TextRender::Init(int SCR_WIDTH, int SCR_HEIGHT, unsigned int fontSize, std::string pathFont, const CoordinateAxis& coordinateAxis)
{
    m_fontSize             = fontSize;
    m_path_font            = pathFont;
    this->m_coordinateAxis = coordinateAxis;
    this->Characters.clear();
    m_textDebugShader = std::make_shared<Common::Shader>((m_projectSourcePath + "shaders/text.vs").c_str(), (m_projectSourcePath + "shaders/text.fs").c_str());
    // glEnable(GL_BLEND);
    // glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    m_textDebugShader->use();
    glm::mat4 projection;
    switch (coordinateAxis)
    {
    case Common::TextRender::CoordinateAxis::LeftBottom2D:
        projection = glm::ortho(0.0f, static_cast<float>(SCR_WIDTH), 0.0f, static_cast<float>(SCR_HEIGHT));
        glUniformMatrix4fv(glGetUniformLocation(m_textDebugShader->m_programID, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
        break;
    case Common::TextRender::CoordinateAxis::LeftTop2D:
        projection = glm::ortho(0.0f, static_cast<float>(SCR_WIDTH), static_cast<float>(SCR_HEIGHT), 0.0f);
        glUniformMatrix4fv(glGetUniformLocation(m_textDebugShader->m_programID, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
        break;
    default:
        break;
    }
    // FreeType
    // --------
    FT_Library ft;
    // All functions return a value different than 0 whenever an error occurred
    if (FT_Init_FreeType(&ft))
    {
        std::cout << "ERROR::FREETYPE: Could not init FreeType Library" << std::endl;
        return;
    }

    // find path to font
    if (m_path_font.empty())
    {
        std::cout << "ERROR::FREETYPE: Failed to load m_path_font" << std::endl;
        return;
    }

    // load font as face
    FT_Face face;
    if (FT_New_Face(ft, m_path_font.c_str(), 0, &face))
    {
        std::cout << "ERROR::FREETYPE: Failed to load font" << std::endl;
        return;
    }
    else
    {
        // set size to load glyphs as
        FT_Set_Pixel_Sizes(face, 0, m_fontSize);

        // disable byte-alignment restriction
        glPixelStorei(GL_UNPACK_ALIGNMENT, 1);

        // load first 128 characters of ASCII set
        for (unsigned char c = 0; c < 128; c++)
        {
            // Load character glyph
            if (FT_Load_Char(face, c, FT_LOAD_RENDER))
            {
                std::cout << "ERROR::FREETYTPE: Failed to load Glyph" << std::endl;
                continue;
            }
            // generate texture
            unsigned int texture;
            glGenTextures(1, &texture);
            glBindTexture(GL_TEXTURE_2D, texture);
            glTexImage2D(
                GL_TEXTURE_2D,
                0,
                GL_RED,
                face->glyph->bitmap.width,
                face->glyph->bitmap.rows,
                0,
                GL_RED,
                GL_UNSIGNED_BYTE,
                face->glyph->bitmap.buffer);
            // set texture options
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
            glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
            // now store character for later use
            Character character = {
                texture,
                glm::ivec2(face->glyph->bitmap.width, face->glyph->bitmap.rows),
                glm::ivec2(face->glyph->bitmap_left, face->glyph->bitmap_top),
                static_cast<unsigned int>(face->glyph->advance.x)};
            Characters.insert(std::pair<char, Character>(c, character));
        }
        glBindTexture(GL_TEXTURE_2D, 0);
    }
    // destroy FreeType once we're finished
    FT_Done_Face(face);
    FT_Done_FreeType(ft);

    // configure VAO/VBO for texture quads
    // -----------------------------------
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 6 * 4, NULL, GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, 4 * sizeof(float), 0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void TextRender::UpdateText(const std::string& text)
{
    switch (m_coordinateAxis)
    {
    case Common::TextRender::CoordinateAxis::LeftBottom2D:
        UpdateTextLeftBottom2D(text);
        break;
    case Common::TextRender::CoordinateAxis::LeftTop2D:
        UpdateTextLeftTop2D(text);
        break;
    default:
        break;
    }
}

void TextRender::UpdateText(const std::string& text, float x, float y, float scale, const glm::vec3& color)
{
    this->x     = x;
    this->y     = y;
    this->scale = scale;
    this->color = color;
    UpdateText(text);
}

void TextRender::SetParam(float x, float y, float scale, const glm::vec3& color)
{
    this->x     = x;
    this->y     = y;
    this->scale = scale;
    this->color = color;
}

// 2D文字，原点在左下角
void TextRender::UpdateTextLeftBottom2D(const std::string& text)
{
    // 关键修改：用临时变量保存初始位置，避免修改成员变量x/y
    float currentX = x;
    float currentY = y;

    // activate corresponding render state
    m_textDebugShader->use();
    glUniform3f(glGetUniformLocation(m_textDebugShader->m_programID, "textColor"), color.x, color.y, color.z);
    glActiveTexture(GL_TEXTURE0);
    glBindVertexArray(VAO);

    // iterate through all characters
    std::string::const_iterator c;
    for (c = text.begin(); c != text.end(); c++)
    {
        Character ch = Characters[*c];

        // 改用临时变量currentX计算位置
        float xpos = currentX + ch.Bearing.x * scale;
        float ypos = currentY - (ch.Size.y - ch.Bearing.y) * scale;

        float w = ch.Size.x * scale;
        float h = ch.Size.y * scale;
        // update VBO for each character
        float vertices[6][4] = {
            {xpos, ypos + h, 0.0f, 0.0f},
            {xpos, ypos, 0.0f, 1.0f},
            {xpos + w, ypos, 1.0f, 1.0f},

            {xpos, ypos + h, 0.0f, 0.0f},
            {xpos + w, ypos, 1.0f, 1.0f},
            {xpos + w, ypos + h, 1.0f, 0.0f}};
        // render glyph texture over quad
        glBindTexture(GL_TEXTURE_2D, ch.TextureID);
        // update content of VBO memory
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);

        glBindBuffer(GL_ARRAY_BUFFER, 0);
        // render quad
        glDrawArrays(GL_TRIANGLES, 0, 6);
        // 累加临时变量currentX，不影响成员变量x
        currentX += (ch.Advance >> 6) * scale;
    }
    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
}

// 2D文字，原点在左上角
void TextRender::UpdateTextLeftTop2D(const std::string& text)
{
    // 关键修改：用临时变量保存初始位置，避免修改成员变量x/y
    float currentX = x;
    float currentY = y;

    // activate corresponding render state
    m_textDebugShader->use();
    glUniform3f(glGetUniformLocation(m_textDebugShader->m_programID, "textColor"), color.x, color.y, color.z);
    glActiveTexture(GL_TEXTURE0);
    glBindVertexArray(VAO);

    // iterate through all characters
    std::string::const_iterator c;
    for (c = text.begin(); c != text.end(); c++)
    {
        Character ch   = Characters[*c];
        float     xpos = currentX + ch.Bearing.x * scale;
        float     ypos = currentY + (this->Characters['H'].Bearing.y - ch.Bearing.y) * scale;

        float w = ch.Size.x * scale;
        float h = ch.Size.y * scale;
        // update VBO for each character
        float vertices[6][4] = {
            {xpos, ypos + h, 0.0f, 1.0f},
            {xpos + w, ypos, 1.0f, 0.0f},
            {xpos, ypos, 0.0f, 0.0f},

            {xpos, ypos + h, 0.0f, 1.0f},
            {xpos + w, ypos + h, 1.0f, 1.0f},
            {xpos + w, ypos, 1.0f, 0.0f}};
        // render glyph texture over quad
        glBindTexture(GL_TEXTURE_2D, ch.TextureID);
        // update content of VBO memory
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);

        glBindBuffer(GL_ARRAY_BUFFER, 0);
        // render quad
        glDrawArrays(GL_TRIANGLES, 0, 6);
        // 累加临时变量currentX，不影响成员变量x
        currentX += (ch.Advance >> 6) * scale;
    }
    glBindVertexArray(0);
    glBindTexture(GL_TEXTURE_2D, 0);
}

TextRender::TextRender(int SCR_WIDTH, int SCR_HEIGHT, unsigned int fontSize, std::string pathFont, const CoordinateAxis& coordinateAxis)
{
    Init(SCR_WIDTH, SCR_HEIGHT, fontSize, pathFont, coordinateAxis);
}
}; // namespace Common
