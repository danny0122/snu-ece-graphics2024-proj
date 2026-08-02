#define GLM_ENABLE_EXPERIMENTAL
#define MIN(X,Y) ((X) < (Y) ? (X) : (Y))  
#define MAX(X,Y) ((X) > (Y) ? (X) : (Y))  
#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtx/transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include "shader.h"
#include "resource_utils.h"
#include <iostream>
#include <vector>
#include "camera.h"
#include "math_utils.h"


void framebuffer_size_callback(GLFWwindow* window, int width, int height);
void mouse_callback(GLFWwindow* window, double xpos, double ypos);
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset);
void processInput(GLFWwindow *window);

bool isKeyboardDone[1024] = {0};

// setting
const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 600;

// camera
Camera camera(glm::vec3(0.0f, 0.0f, 1.0f));
float lastX = SCR_WIDTH / 2.0f;
float lastY = SCR_HEIGHT / 2.0f;
bool firstMouse = true;


// timing
float deltaTime = 0.0f;	// time between current frame and last frame
float lastFrame = 0.0f;

bool print_outer_line = true;

int main()
{
    // glfw: initialize and configure
    // ------------------------------
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE); // uncomment this statement to fix compilation on OS X
#endif

    // glfw window creation
    // --------------------
    GLFWwindow* window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "LearnOpenGL", NULL, NULL);
    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    glfwSetCursorPosCallback(window, mouse_callback);
    glfwSetScrollCallback(window, scroll_callback);

    // tell GLFW to capture our mouse
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    // glad: load all OpenGL function pointers
    // ---------------------------------------
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        std::cout << "Failed to initialize GLAD" << std::endl;
        return -1;
    }

    // configure global opengl state
    // -----------------------------
    glEnable(GL_DEPTH_TEST);
    

    // build and compile our shader program
    // ------------------------------------
    // TODO: define 3 shaders
    // (1) geometry shader for spline render.
    // (2) simple shader for spline's outer line render.
    // (optional) (3) tessellation shader for bezier surface.
    
    Shader spline_shader("../shaders/splines/spline_shader.vs", "../shaders/splines/spline_shader.fs", "../shaders/splines/spline_shader.gs");
    Shader outer_shader("../shaders/outer_line_shader.vs", "../shaders/outer_line_shader.fs");
    //Shader bezier_surface_shader("../shaders/bezier_surface/tess.vs", "../shaders/bezier_surface/tess.fs", "../shaders/bezier_surface/tess.gs", "../shaders/bezier_surface/tess.tcs", "../shaders/bezier_surface/tess.tes");


    // TODO : load requied model and save data to VAO. 
    // Implement and use loadSplineControlPoints/loadBezierSurfaceControlPoints in resource_utils.h

    VAO *spline_simple_vao = loadSplineControlPoints("../resources/spline_control_point_data/spline_simple.txt");
    VAO *spline_u_vao = loadSplineControlPoints("../resources/spline_control_point_data/spline_u.txt");
    VAO *spline_complex_vao = loadSplineControlPoints("../resources/spline_control_point_data/spline_complex.txt");

    // render loop
    // -----------
    float oldTime = 0;
    while (!glfwWindowShouldClose(window))
    {
        float currentTime = glfwGetTime();
        float dt = currentTime - oldTime;
        deltaTime = dt;

        oldTime = currentTime;

        // input
        // -----
        processInput(window);

        // render
        // ------
        glClearColor(0.2f, 0.3f, 0.3f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);


        // TODO : render splines
        // (1) render simple spline with 4 control points for Bezier, Catmull-Rom and B-spline.
        // (2) render 'u' using Bezier spline
        // (3) render loop using Catmull-Rom spline and B-spline.
        // You have to also render outer line of control points!

        float scales[] = {0.3f, 0.3f, 0.3f, 0.3f*0.3f, 0.3f, 0.3f};
        glm::vec3 moves[] = { 
            glm::vec3(-0.6f, 0.4f, 0.0f),
            glm::vec3( 0.0f, 0.4f, 0.0f),
            glm::vec3( 0.6f, 0.4f, 0.0f),
            glm::vec3(-0.8f,-0.6f, 0.0f),
            glm::vec3( 0.0f,-0.4f, 0.0f),
            glm::vec3( 0.6f,-0.4f, 0.0f),
        };

        glm::mat4 Bezier, Catmull, B_spline;

        Bezier = glm::mat4(-1,3,-3,1, 
                            3,-6,3,0,
                            -3,3,0,0,
                            1,0,0,0);

        B_spline = glm::mat4(-1,3,-3,1,
                            3,-6,3,0,
                            -3,0,3,0,
                            1,4,1,0);  
        
        Catmull = glm::mat4(-1,3,-3,1, 
                            2,-5,4,-1,
                            -1,0,1,0,
                            0,2,0,0);

        
        //spline

        spline_shader.use();

        spline_shader.setVec3("move", moves[0]);
        spline_shader.setFloat("scale", scales[0]);
        spline_shader.setMat4("spline_matrix", Bezier);
        glBindVertexArray(spline_simple_vao->ID);
        glDrawArrays(GL_LINE_STRIP_ADJACENCY, 0, spline_simple_vao->dataSize);

        spline_shader.setVec3("move", moves[1]);
        spline_shader.setFloat("scale", scales[1]);
        spline_shader.setMat4("spline_matrix", B_spline);
        glBindVertexArray(spline_simple_vao->ID);
        glDrawArrays(GL_LINE_STRIP_ADJACENCY, 0, spline_simple_vao->dataSize);

        spline_shader.setVec3("move", moves[2]);
        spline_shader.setFloat("scale", scales[2]);
        spline_shader.setMat4("spline_matrix", Catmull);
        glBindVertexArray(spline_simple_vao->ID);
        glDrawArrays(GL_LINE_STRIP_ADJACENCY, 0, spline_simple_vao->dataSize);

        spline_shader.setVec3("move", moves[3]);
        spline_shader.setFloat("scale", scales[3]);
        spline_shader.setMat4("spline_matrix", Bezier);
        glBindVertexArray(spline_u_vao->ID);
        glDrawArrays(GL_LINES_ADJACENCY, 0, spline_u_vao->dataSize);

        spline_shader.setVec3("move", moves[4]);
        spline_shader.setFloat("scale", scales[4]);
        spline_shader.setMat4("spline_matrix", B_spline);
        glBindVertexArray(spline_complex_vao->ID);
        glDrawArrays(GL_LINE_STRIP_ADJACENCY, 0, spline_complex_vao->dataSize);

        spline_shader.setVec3("move", moves[5]);
        spline_shader.setFloat("scale", scales[5]);
        spline_shader.setMat4("spline_matrix", Catmull);
        glBindVertexArray(spline_complex_vao->ID);
        glDrawArrays(GL_LINE_STRIP_ADJACENCY, 0, spline_complex_vao->dataSize);


        //outer

        if(print_outer_line){

        outer_shader.use();

        outer_shader.setVec3("move", moves[0]);
        outer_shader.setFloat("scale", scales[0]);
        glBindVertexArray(spline_simple_vao->ID);
        glDrawArrays(GL_LINE_STRIP, 0, spline_simple_vao->dataSize);

        outer_shader.setVec3("move", moves[1]);
        outer_shader.setFloat("scale", scales[1]);
        glBindVertexArray(spline_simple_vao->ID);
        glDrawArrays(GL_LINE_STRIP, 0, spline_simple_vao->dataSize);

        outer_shader.setVec3("move", moves[2]);
        outer_shader.setFloat("scale", scales[2]);
        glBindVertexArray(spline_simple_vao->ID);
        glDrawArrays(GL_LINE_STRIP, 0, spline_simple_vao->dataSize);

        outer_shader.setVec3("move", moves[3]);
        outer_shader.setFloat("scale", scales[3]);
        glBindVertexArray(spline_u_vao->ID);
        glDrawArrays(GL_LINE_STRIP, 0, spline_u_vao->dataSize);

        outer_shader.setVec3("move", moves[4]);
        outer_shader.setFloat("scale", scales[4]);
        glBindVertexArray(spline_complex_vao->ID);
        glDrawArrays(GL_LINE_STRIP, 0, spline_complex_vao->dataSize);

        outer_shader.setVec3("move", moves[5]);
        outer_shader.setFloat("scale", scales[5]);
        glBindVertexArray(spline_complex_vao->ID);
        glDrawArrays(GL_LINE_STRIP, 0, spline_complex_vao->dataSize);

        }


        // (Optional) TODO : render Bezier surfaces using tessellation shader.
        




        
        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    // optional: de-allocate all resources once they've outlived their purpose:
    // ------------------------------------------------------------------------
    //glDeleteVertexArrays(1,&VAO);
    //glDeleteBuffers(1, &VBO);

    // glfw: terminate, clearing all previously allocated GLFW resources.
    // ------------------------------------------------------------------
    glfwTerminate();
    return 0;
}

// process all input: query GLFW whether relevant keys are pressed/released this frame and react accordingly
// ---------------------------------------------------------------------------------------------------------
void processInput(GLFWwindow *window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS)
        glfwSetWindowShouldClose(window, true);

    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
        camera.ProcessKeyboard(FORWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
        camera.ProcessKeyboard(BACKWARD, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        camera.ProcessKeyboard(LEFT, deltaTime);
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        camera.ProcessKeyboard(RIGHT, deltaTime);

    // TODO : 
    // (1) (for spline) if we press key 9, toggle whether to render outer line. 
    // (2) (Optional, for Bezier surface )if we press key 0, toggle GL_FILL and GL_LINE.

    if (glfwGetKey(window, GLFW_KEY_9) == GLFW_RELEASE){
        isKeyboardDone[GLFW_KEY_9] = false;
    }

    if (glfwGetKey(window, GLFW_KEY_9) == GLFW_PRESS && !isKeyboardDone[GLFW_KEY_9]){
        isKeyboardDone[GLFW_KEY_9] = true;
        print_outer_line = !print_outer_line;
    }
    
}

// glfw: whenever the window size changed (by OS or user resize) this callback function executes
// ---------------------------------------------------------------------------------------------
void framebuffer_size_callback(GLFWwindow* window, int width, int height)
{
    // make sure the viewport matches the new window dimensions; note that width and 
    // height will be significantly larger than specified on retina displays.
    glViewport(0, 0, width, height);
}


// glfw: whenever the mouse moves, this callback is called
// -------------------------------------------------------
void mouse_callback(GLFWwindow* window, double xpos, double ypos)
{
    if (firstMouse)
    {
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xoffset = xpos - lastX;
    float yoffset = lastY - ypos; // reversed since y-coordinates go from bottom to top

    lastX = xpos;
    lastY = ypos;

    camera.ProcessMouseMovement(xoffset, yoffset);
}

// glfw: whenever the mouse scroll wheel scrolls, this callback is called
// ----------------------------------------------------------------------
void scroll_callback(GLFWwindow* window, double xoffset, double yoffset)
{
    camera.ProcessMouseScroll(yoffset);
}