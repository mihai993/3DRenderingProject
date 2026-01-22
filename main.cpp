#include <iostream>
#include <vector>
#include <cstdlib>
#include <ctime>

#if defined(__APPLE__)
#define GLFW_INCLUDE_GLCOREARB
#define GL_SILENCE_DEPRECATION
#else
#define GLEW_STATIC
#include <GL/glew.h>
#endif

#include <GLFW/glfw3.h> 

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "Window.h"
#include "Shader.hpp"
#include "Camera.hpp"
#include "Model3D.hpp"

gps::Window myWindow;

gps::Shader sceneShader;
gps::Shader shadowShader;
gps::Shader rainShader;

gps::Model3D sceneModel;

float deltaTime = 0.0f;
float lastFrame = 0.0f;


gps::Camera myCamera(
    glm::vec3(0.0f, 2.0f, 10.0f),
    glm::vec3(0.0f, 1.5f, 0.0f),
    glm::vec3(0.0f, 1.0f, 0.0f)
);


bool firstMouse = true;
double lastX = 640.0;
double lastY = 400.0;
float mouseSensitivity = 0.10f;

bool wireframe = false;


glm::vec3 dirLightDir = glm::normalize(glm::vec3(-0.6f, -1.0f, -0.4f));
glm::vec3 dirLightColor(1.0f);


glm::vec3 pointLightPos(0.0f, 6.0f, 0.0f);
glm::vec3 pointLightColor(1.0f, 0.85f, 0.65f);


glm::vec3 fogColor(0.92f, 0.95f, 1.0f);
float fogDensity = 0.020f;


GLuint shadowMapFBO = 0;
GLuint depthMapTexture = 0;
const GLuint SHADOW_WIDTH = 4096;
const GLuint SHADOW_HEIGHT = 4096;


bool rainEnabled = false;
float rainPointSize = 18.0f;

struct RainDrop {
    glm::vec3 pos;
    float speed;
};

const int RAIN_COUNT = 9000;
std::vector<RainDrop> rain;

GLuint rainVAO = 0;
GLuint rainVBO = 0;

glm::vec3 rainHalfSize(18.0f, 0.0f, 18.0f);
float rainTop = 12.0f;
float rainBottom = -2.5f;



static float frand(float a, float b) {
    return a + (b - a) * (float(rand()) / float(RAND_MAX));
}

static glm::mat4 computeModelMatrix() {
    glm::mat4 m(1.0f);
    m = glm::translate(m, glm::vec3(0.0f, -1.0f, -5.0f));
    m = glm::scale(m, glm::vec3(0.01f));
    return m;
}

static glm::mat4 computeLightSpaceTrMatrix() {
    glm::vec3 lightPos = -dirLightDir * 25.0f;

    glm::mat4 lightView = glm::lookAt(
        lightPos,
        glm::vec3(0.0f),
        glm::vec3(0.0f, 1.0f, 0.0f)
    );

    glm::mat4 lightProj = glm::ortho(
        -18.0f, 18.0f,
        -18.0f, 18.0f,
        1.0f, 80.0f
    );

    return lightProj * lightView;
}



static void keyCallback(GLFWwindow* window, int key, int, int action, int) {
    if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    if (key == GLFW_KEY_R && action == GLFW_PRESS) {
        rainEnabled = !rainEnabled;
        std::cout << "Rain: " << (rainEnabled ? "ON\n" : "OFF\n");
    }

    if (key == GLFW_KEY_P && action == GLFW_PRESS) {
        wireframe = !wireframe;
        glPolygonMode(GL_FRONT_AND_BACK, wireframe ? GL_LINE : GL_FILL);
        std::cout << "Wireframe: " << (wireframe ? "ON\n" : "OFF\n");
    }
}

static void mouseCallback(GLFWwindow*, double xpos, double ypos) {
    if (firstMouse) {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
        return;
    }

    float xoffset = float(xpos - lastX) * mouseSensitivity;
    float yoffset = float(lastY - ypos) * mouseSensitivity;

    lastX = xpos;
    lastY = ypos;

    myCamera.rotate(yoffset, xoffset);
}

static void processMovement() {
    GLFWwindow* w = myWindow.getWindow();
    float speed = 3.5f * deltaTime;

    if (glfwGetKey(w, GLFW_KEY_W) == GLFW_PRESS) myCamera.move(gps::MOVE_FORWARD, speed);
    if (glfwGetKey(w, GLFW_KEY_S) == GLFW_PRESS) myCamera.move(gps::MOVE_BACKWARD, speed);
    if (glfwGetKey(w, GLFW_KEY_A) == GLFW_PRESS) myCamera.move(gps::MOVE_LEFT, speed);
    if (glfwGetKey(w, GLFW_KEY_D) == GLFW_PRESS) myCamera.move(gps::MOVE_RIGHT, speed);
}



static void initShadowMap() {
    glGenFramebuffers(1, &shadowMapFBO);

    glGenTextures(1, &depthMapTexture);
    glBindTexture(GL_TEXTURE_2D, depthMapTexture);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT,
        SHADOW_WIDTH, SHADOW_HEIGHT, 0,
        GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);

    float border[] = { 1, 1, 1, 1 };
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, border);

    glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT,
        GL_TEXTURE_2D, depthMapTexture, 0);

    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}



static void initRain() {
    rain.resize(RAIN_COUNT);
    for (auto& r : rain) {
        r.pos = glm::vec3(0.0f);
        r.speed = frand(4.0f, 9.0f); 
    }

    glGenVertexArrays(1, &rainVAO);
    glGenBuffers(1, &rainVBO);

    glBindVertexArray(rainVAO);
    glBindBuffer(GL_ARRAY_BUFFER, rainVBO);
    glBufferData(GL_ARRAY_BUFFER, RAIN_COUNT * sizeof(glm::vec3), nullptr, GL_STREAM_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);

    glBindVertexArray(0);
}

static void updateRain() {
    glm::vec3 camPos = myCamera.getPosition();

    glm::vec3 minB = camPos + glm::vec3(-rainHalfSize.x, rainBottom, -rainHalfSize.z);
    glm::vec3 maxB = camPos + glm::vec3(rainHalfSize.x, rainTop, rainHalfSize.z);

    std::vector<glm::vec3> pts(RAIN_COUNT);

    for (int i = 0; i < RAIN_COUNT; i++) {
        if (rain[i].pos == glm::vec3(0.0f)) {
            rain[i].pos = glm::vec3(
                frand(minB.x, maxB.x),
                frand(minB.y, maxB.y),
                frand(minB.z, maxB.z)
            );
        }

        rain[i].pos.y -= rain[i].speed * deltaTime;

        rain[i].pos.x += 1.2f * deltaTime;
        rain[i].pos.z += 0.3f * deltaTime;

        if (rain[i].pos.y < minB.y) {
            rain[i].pos.x = frand(minB.x, maxB.x);
            rain[i].pos.y = maxB.y;
            rain[i].pos.z = frand(minB.z, maxB.z);
            rain[i].speed = frand(4.0f, 9.0f);
        }

        pts[i] = rain[i].pos;
    }

    glBindBuffer(GL_ARRAY_BUFFER, rainVBO);
    glBufferSubData(GL_ARRAY_BUFFER, 0, RAIN_COUNT * sizeof(glm::vec3), pts.data());
}

static void renderRain(const glm::mat4& view, const glm::mat4& projection) {
    rainShader.useShaderProgram();

    glUniformMatrix4fv(glGetUniformLocation(rainShader.shaderProgram, "view"),
        1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(rainShader.shaderProgram, "projection"),
        1, GL_FALSE, glm::value_ptr(projection));

    glUniform4f(glGetUniformLocation(rainShader.shaderProgram, "rainColor"),
        0.75f, 0.80f, 0.90f, 0.70f);

    glUniform1f(glGetUniformLocation(rainShader.shaderProgram, "pointSize"),
        rainPointSize);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    glDisable(GL_DEPTH_TEST);

    glBindVertexArray(rainVAO);
    glDrawArrays(GL_POINTS, 0, RAIN_COUNT);
    glBindVertexArray(0);

    glEnable(GL_DEPTH_TEST);
    glDisable(GL_BLEND);
}



static void init() {
    myWindow.Create(1280, 800, "OpenGL_Project_MMB");

    glfwSetKeyCallback(myWindow.getWindow(), keyCallback);
    glfwSetCursorPosCallback(myWindow.getWindow(), mouseCallback);
    glfwSetInputMode(myWindow.getWindow(), GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    glEnable(GL_PROGRAM_POINT_SIZE);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_FRAMEBUFFER_SRGB);

    glClearColor(fogColor.r, fogColor.g, fogColor.b, 1.0f);

    sceneShader.loadShader("shaders/basic.vert", "shaders/basic.frag");
    shadowShader.loadShader("shaders/shadow.vert", "shaders/shadow.frag");
    rainShader.loadShader("shaders/rain.vert", "shaders/rain.frag");

    sceneModel.LoadModel("models/sponza/sponza.obj");

    initShadowMap();

    srand((unsigned)time(nullptr));
    initRain();
}



static void renderFrame() {
    float current = (float)glfwGetTime();
    deltaTime = current - lastFrame;
    lastFrame = current;
    if (deltaTime > 0.05f) deltaTime = 0.05f;

    processMovement();

    WindowDimensions dim = myWindow.getWindowDimensions();

    glm::mat4 model = computeModelMatrix();
    glm::mat4 lightSpace = computeLightSpaceTrMatrix();


    glViewport(0, 0, SHADOW_WIDTH, SHADOW_HEIGHT);
    glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
    glClear(GL_DEPTH_BUFFER_BIT);

    glEnable(GL_POLYGON_OFFSET_FILL);
    glPolygonOffset(2.0f, 4.0f);

    shadowShader.useShaderProgram();
    glUniformMatrix4fv(glGetUniformLocation(shadowShader.shaderProgram, "lightSpaceTrMatrix"),
        1, GL_FALSE, glm::value_ptr(lightSpace));
    glUniformMatrix4fv(glGetUniformLocation(shadowShader.shaderProgram, "model"),
        1, GL_FALSE, glm::value_ptr(model));

    sceneModel.Draw(shadowShader);

    glDisable(GL_POLYGON_OFFSET_FILL);
    glBindFramebuffer(GL_FRAMEBUFFER, 0);


    glViewport(0, 0, dim.width, dim.height);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glm::mat4 view = myCamera.getViewMatrix();
    glm::mat4 projection = glm::perspective(glm::radians(60.0f),
        (float)dim.width / (float)dim.height, 0.1f, 200.0f);

    glm::mat3 normalMatrix = glm::mat3(glm::transpose(glm::inverse(model)));

    sceneShader.useShaderProgram();

    glUniformMatrix4fv(glGetUniformLocation(sceneShader.shaderProgram, "model"), 1, GL_FALSE, glm::value_ptr(model));
    glUniformMatrix4fv(glGetUniformLocation(sceneShader.shaderProgram, "view"), 1, GL_FALSE, glm::value_ptr(view));
    glUniformMatrix4fv(glGetUniformLocation(sceneShader.shaderProgram, "projection"), 1, GL_FALSE, glm::value_ptr(projection));
    glUniformMatrix4fv(glGetUniformLocation(sceneShader.shaderProgram, "lightSpaceTrMatrix"), 1, GL_FALSE, glm::value_ptr(lightSpace));
    glUniformMatrix3fv(glGetUniformLocation(sceneShader.shaderProgram, "normalMatrix"), 1, GL_FALSE, glm::value_ptr(normalMatrix));


    glUniform3fv(glGetUniformLocation(sceneShader.shaderProgram, "lightDir"), 1, glm::value_ptr(dirLightDir));
    glUniform3fv(glGetUniformLocation(sceneShader.shaderProgram, "lightColor"), 1, glm::value_ptr(dirLightColor));


    glUniform3fv(glGetUniformLocation(sceneShader.shaderProgram, "pointLightPos"), 1, glm::value_ptr(pointLightPos));
    glUniform3fv(glGetUniformLocation(sceneShader.shaderProgram, "pointLightColor"), 1, glm::value_ptr(pointLightColor));

    glUniform3fv(glGetUniformLocation(sceneShader.shaderProgram, "viewPos"), 1, glm::value_ptr(myCamera.getPosition()));


    glUniform3fv(glGetUniformLocation(sceneShader.shaderProgram, "fogColor"), 1, glm::value_ptr(fogColor));
    glUniform1f(glGetUniformLocation(sceneShader.shaderProgram, "fogDensity"), fogDensity);


    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_2D, depthMapTexture);
    glUniform1i(glGetUniformLocation(sceneShader.shaderProgram, "shadowMap"), 3);

    sceneModel.Draw(sceneShader);

    // Rain
    if (rainEnabled) {
        updateRain();
        renderRain(view, projection);
    }
}

int main() {
    init();

    while (!glfwWindowShouldClose(myWindow.getWindow())) {
        renderFrame();
        glfwSwapBuffers(myWindow.getWindow());
        glfwPollEvents();
    }

    if (rainVBO) glDeleteBuffers(1, &rainVBO);
    if (rainVAO) glDeleteVertexArrays(1, &rainVAO);
    if (depthMapTexture) glDeleteTextures(1, &depthMapTexture);
    if (shadowMapFBO) glDeleteFramebuffers(1, &shadowMapFBO);

    myWindow.Delete();
    return 0;
}
