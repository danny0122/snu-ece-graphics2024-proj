#ifndef CAMERA_H
#define CAMERA_H

#include <glad/glad.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <vector>

// Defines several possible options for camera movement. Used as abstraction to stay away from window-system specific input methods
enum Camera_Movement {
    FORWARD,
    BACKWARD,
    LEFT,
    RIGHT
};

// Default camera values
const float YAW         =  0.0f;
const float PITCH       =  0.0f;
const float SPEED       =  5.0f; //2.5f;
const float SENSITIVITY =  0.1f;
const float ZOOM        =  45.0f; //(FOV)


// An abstract camera class that processes input and calculates the corresponding Euler Angles, Vectors and Matrices for use in OpenGL
class Camera
{
public:
    // Camera Attributes
    glm::vec3 Position;
    glm::vec3 Front;
    glm::vec3 Up;
    glm::vec3 Right;
    glm::vec3 WorldUp;
    // Euler Angles
    float Yaw;
    float Pitch;
    // Camera options
    float MovementSpeed;
    float MouseSensitivity;
    float Zoom;

    // interpolation
    float coef = 0.0f;
    glm::vec3 startPosition;
    float startYaw;
    float startPitch;
    glm::vec3 targetPosition;
    float targetYaw;
    float targetPitch;
    // 0: no interpolation, 1: yaw/pitch interpolation, 2: quaternion interpolation
    int interpolationType = 0; 
    glm::mat4 rotationMatrix;
    
    // Constructor with vectors
    Camera(glm::vec3 position = glm::vec3(0.0f, 0.0f, 0.0f), glm::vec3 up = glm::vec3(0.0f, 1.0f, 0.0f), float yaw = YAW, float pitch = PITCH) : Front(glm::vec3(0.0f, 0.0f, -1.0f)), MovementSpeed(SPEED), MouseSensitivity(SENSITIVITY), Zoom(ZOOM)
    {
        // TODO : fill in
        Position = position;
        Up = up;
        Yaw = yaw;
        Pitch = pitch;
        
        updateCameraVectors();
                
    }

    // Constructor with scalar values
    Camera(float posX, float posY, float posZ, float upX, float upY, float upZ, float yaw, float pitch) : Front(glm::vec3(0.0f, 0.0f, -1.0f)), MovementSpeed(SPEED), MouseSensitivity(SENSITIVITY), Zoom(ZOOM)
    {
        // TODO : fill in
        Position = glm::vec3(posX, posY, posZ);
        Up = glm::vec3(upX, upY, upZ);
        Yaw = yaw;
        Pitch = pitch;

    }

    void startYawPitchInterpolation(Camera targetCamera){
        if(interpolationType != 0) return;
        interpolationType = 1;
        startPosition = Position;
        startYaw = Yaw;
        startPitch = Pitch;
        targetPosition = targetCamera.Position;
        targetYaw = targetCamera.Yaw;
        if( Yaw - targetYaw > 180.0f)
            targetYaw += 360.0f;
        if( Yaw - targetYaw < -180.0f)
            targetYaw -= 360.0f;
        targetPitch = targetCamera.Pitch;

        coef = 0.0f;

        std::cout << "Start Yaw Pitch Interpolation from (Yaw, Pitch) = " << Yaw << ", " << Pitch << " to " << targetCamera.Yaw << ", " << targetCamera.Pitch << std::endl;
    }

    void startQuaternionInterpolation(Camera targetCamera){
        if(interpolationType != 0) return;
        interpolationType = 2;
        startPosition = Position;
        startYaw = Yaw;
        startPitch = Pitch;
        targetPosition = targetCamera.Position;
        targetYaw = targetCamera.Yaw;
        targetPitch = targetCamera.Pitch;
        coef = 0.0f;

        std::cout << "Start Quaternion Interpolation from (Yaw, Pitch) = " << Yaw << ", " << Pitch << " to " << targetCamera.Yaw << ", " << targetCamera.Pitch << std::endl;
        //std::cout << "Front : " << Front.x << " " << Front.y << " " << Front.z << std::endl;
        //std::cout << "Up : " << Up.x << " " << Up.y << " " << Up.z << std::endl;
    }

    void processInterpolation(){
        if(interpolationType == 0) return;
        coef += 0.01f;
        if(coef >= 1.0f){
            coef = 1.0f;
        }
        if(interpolationType == 1){
            Position = startPosition + (targetPosition - startPosition) * coef;
            Yaw = startYaw + (targetYaw - startYaw) * coef;
            Pitch = startPitch + (targetPitch - startPitch) * coef;
        }
        else if(interpolationType == 2){
            // glm::quat
            glm::quat startQuat = glm::quat(glm::vec3(glm::radians(startPitch), glm::radians(startYaw), 0.0f));
            glm::quat targetQuat = glm::quat(glm::vec3(glm::radians(targetPitch), glm::radians(targetYaw), 0.0f));
            glm::quat interQuat = glm::slerp(startQuat, targetQuat, coef);
            /*glm::vec3 interEuler = glm::eulerAngles(interQuat);
            Pitch = glm::degrees(interEuler.x);
            Yaw = glm::degrees(interEuler.y);
            if (Pitch > 90.0f){
                Pitch -= 180.0f;
                Yaw = 180.0f - Yaw;
            }
            if (Pitch < -90.0f){
                Pitch += 180.0f;
                Yaw = 180.0f - Yaw;
            }
            if( Yaw > 180.0f)
                Yaw -= 360.0f;
            if( Yaw < -180.0f)
                Yaw += 360.0f;*/
            rotationMatrix = glm::mat4_cast(interQuat);
            Position = startPosition + (targetPosition - startPosition) * coef;
        }
        if(coef == 1.0f){
            interpolationType = 0;
            Yaw = targetYaw;
            Pitch = targetPitch;
            if( Yaw > 180.0f)
                Yaw -= 360.0f;
            if( Yaw < -180.0f)
                Yaw += 360.0f;
            std::cout << "End Interpolation" << std::endl;
        }
        updateCameraVectors();
    }


    // Returns the view matrix calculated using Euler Angles and the LookAt Matrix
    glm::mat4 GetViewMatrix()
    {
        // TODO : fill in
        return glm::lookAt(Position, Position + Front, Up);

    }


    // Processes input received from any keyboard-like input system. Accepts input parameter in the form of camera defined ENUM (to abstract it from windowing systems)
    void ProcessKeyboard(Camera_Movement direction, float deltaTime)
    {
        // TODO : fill in

        if(interpolationType != 0) return;

        float move = MovementSpeed * deltaTime;
        if (direction == FORWARD)
            Position += Front * move;
        if (direction == BACKWARD)
            Position -= Front * move;
        if (direction == LEFT)
            Position -= Right * move;
        if (direction == RIGHT)
            Position += Right * move;

    }

    // Processes input received from a mouse input system. Expects the offset value in both the x and y direction.
    void ProcessMouseMovement(float xoffset, float yoffset, GLboolean constrainPitch = true)
    {
        // TODO : fill in
        // pitch between -89 and 89 degree

        if(interpolationType != 0) return;

        Yaw += xoffset * MouseSensitivity;
        Pitch += yoffset * MouseSensitivity;
        if( Pitch > 89.0f)
            Pitch = 89.0f;
        if( Pitch < -89.0f)
            Pitch = -89.0f;
        if( Yaw > 180.0f)
            Yaw -= 360.0f;
        if( Yaw < -180.0f)
            Yaw += 360.0f;

        updateCameraVectors();

    }

    // Processes input received from a mouse scroll-wheel event. Only requires input on the vertical wheel-axis
    void ProcessMouseScroll(float yoffset)
    {
        // TODO : fill in

        Zoom -= yoffset;
        if( Zoom < 2.0f)
            Zoom = 2.0f;
        if( Zoom > 120.0f)
            Zoom = 120.0f;
    }

private:
    // Calculates the front vector from the Camera's (updated) Euler Angles
    void updateCameraVectors()
    {
        // TODO : fill in

        std::cout << std::fixed;
        std::cout.precision(7);

        if(interpolationType == 2){
            Front = glm::vec3(rotationMatrix * glm::vec4(0.0f, 0.0f, -1.0f, 0.0f));
            Up = glm::vec3(rotationMatrix * glm::vec4(0.0f, 1.0f, 0.0f, 0.0f));
            Right = glm::cross(Front, Up);
            Front.x = -Front.x;
            Up.x = -Up.x;

            
            //std::cout << "Front : " << Front.x << " " << Front.y << " " << Front.z << std::endl;
            //std::cout << "Up : " << Up.x << " " << Up.y << " " << Up.z << std::endl;
            std::cout << "Right : " << Right.x << " " << Right.y << " " << Right.z << std::endl;
            //std::cout << "coef : " << coef << std::endl;

            // std::cout << "rotationMatrix : " << rotationMatrix[0][0] << " " << rotationMatrix[0][1] << " " << rotationMatrix[0][2] << " " << rotationMatrix[0][3] << std::endl;
            // std::cout << "rotationMatrix : " << rotationMatrix[1][0] << " " << rotationMatrix[1][1] << " " << rotationMatrix[1][2] << " " << rotationMatrix[1][3] << std::endl;
            // std::cout << "rotationMatrix : " << rotationMatrix[2][0] << " " << rotationMatrix[2][1] << " " << rotationMatrix[2][2] << " " << rotationMatrix[2][3] << std::endl;
            // std::cout << "rotationMatrix : " << rotationMatrix[3][0] << " " << rotationMatrix[3][1] << " " << rotationMatrix[3][2] << " " << rotationMatrix[3][3] << std::endl;

            return;
        }

        glm::mat3 YawMatrix;
        glm::mat3 PitchMatrix;
        float yawRad = glm::radians(Yaw);
        float pitchRad = glm::radians(Pitch);

        Front = glm::vec3(0.0f, 0.0f, -1.0f);
        Up = glm::vec3(0.0f, 1.0f, 0.0f);
        YawMatrix = glm::mat3(cos(yawRad), 0, sin(yawRad), 0, 1, 0, -sin(yawRad), 0, cos(yawRad));
        PitchMatrix = glm::mat3(1, 0, 0, 0, cos(pitchRad), sin(pitchRad), 0, -sin(pitchRad), cos(pitchRad));
        Front = YawMatrix * PitchMatrix * Front;
        Up = YawMatrix * PitchMatrix * Up;
        Right = glm::cross(Front, Up);

        if(interpolationType == 1){
             std::cout << "Right : " << Right.x << " " << Right.y << " " << Right.z << std::endl;
             //std::cout << "Yaw Pitch : " << Yaw << " " << Pitch << std::endl;
             //std::cout << "coef : " << coef << std::endl;
        }
    }
};
#endif