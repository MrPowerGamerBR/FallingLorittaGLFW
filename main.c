#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <glad/glad.h>
#include <GLFW/glfw3.h>
// We define the STB_IMAGE_IMPLEMENTATION because we WANT to include the implementation (the method bodies) defined in the stb_image.h!
#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>
#define STB_IMAGE_WRITE_IMPLEMENTATION
#include <stb_image_write.h>

#define WINDOW_WIDTH  640
#define WINDOW_HEIGHT 480
#define SPRITE_SIZE   64.0f

// my friend Claude said:
// "One small note: Mouse mouse = {}; is valid in C99/C11 and zero-initializes the struct, so all held_buttons start as false — which is what you want."
// So we are BING CHILLIN
typedef struct {
    float mouse_x;
    float mouse_y;
    bool held_buttons[GLFW_MOUSE_BUTTON_LAST];
} Mouse;

Mouse mouse = {
    .mouse_x = 0,
    .mouse_y = 0
};

typedef struct {
    GLuint vao;
    GLuint vbo;
} Mesh;

typedef struct {
    GLuint textureId;
    int width;
    int height;
    bool valid;
} TextureData;

typedef struct {
    float x;
    float y;
    float gravity;
} LorittaEntity;

void key_callback(GLFWwindow *window, int key, int scancode, int action, int mods) {
    printf("I pressed %d\n", key);
}

void cursor_callback(GLFWwindow *window, double xpos, double ypos) {
    // Adding a printf here causes the entire rendering to slow down!
    // printf("The mouse is at %f, %f\n", xpos, ypos);

    mouse.mouse_x = xpos;
    mouse.mouse_y = WINDOW_HEIGHT - ypos;
}

void mouse_button_callback(GLFWwindow *window, int button, int action, int mods) {
    bool pressed = action;

    mouse.held_buttons[button] = pressed;
}

char *read_file(const char *path) {
    // Open the file, "rb" means "reading in binary mode"
    // (So it is like inputStream() in Kotlin)
    FILE *f = fopen(path, "rb");
    if (!f) return NULL;

    // Then we need to get the length of the "stream" (in this case, the file)
    fseek(f, 0, SEEK_END);
    long len = ftell(f);
    rewind(f);

    // Now we alloc the length of the file...
    // The reason why it is +1 is because we will append NULL (\0) at the end of the string
    char *buf = malloc(len + 1);
    // oops, it didn't fit in memory! bail out!
    if (!buf) {
        fclose(f);
        return NULL;
    }

    // This is like readAllBytes() in Kotlin
    fread(buf, 1, len, f);
    buf[len] = '\0';

    // And finally, close the file so the handle does not leak!
    fclose(f);

    // And return the contents of the string (don't forget to free this later!!!)
    return buf;
}

GLuint compile_shader(GLenum type, const char *src) {
    GLuint shader = glCreateShader(type);
    glShaderSource(shader, 1, &src, NULL);
    glCompileShader(shader);

    int success;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &success);
    if (!success) {
        char log[512];
        glGetShaderInfoLog(shader, 512, NULL, log);
        fprintf(stderr, "Shader compile error: %s\n", log);
    }
    return shader;
}

GLuint create_program(const char *vert_src, const char *frag_src) {
    GLuint vert = compile_shader(GL_VERTEX_SHADER, vert_src);
    GLuint frag = compile_shader(GL_FRAGMENT_SHADER, frag_src);

    GLuint program = glCreateProgram();
    glAttachShader(program, vert);
    glAttachShader(program, frag);
    glLinkProgram(program);

    int success;
    glGetProgramiv(program, GL_LINK_STATUS, &success);
    if (!success) {
        char log[512];
        glGetProgramInfoLog(program, 512, NULL, log);
        fprintf(stderr, "Program link error: %s\n", log);
    }

    glDeleteShader(vert);
    glDeleteShader(frag);
    return program;
}

GLuint create_program_from_file(const char *vert_src_file, const char *frag_src_file) {
    char *vertex_src = read_file(vert_src_file);
    if (vertex_src == NULL) {
        fprintf(stderr, "Failed to read vertex shader %s!", vert_src_file);
        return 0;
    }

    char *fragment_src = read_file(frag_src_file);
    if (fragment_src == NULL) {
        free(vertex_src);
        fprintf(stderr, "Failed to read fragment shader %s!", frag_src_file);
        return 0;
    }

    GLuint program = create_program(vertex_src, fragment_src);

    // We should not forget to clean after ourselves!!
    free(vertex_src);
    free(fragment_src);

    return program;
}

void draw_mesh(Mesh *mesh) {
    glBindVertexArray(mesh->vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
}

// const is like "val" in Kotlin, the compiler ENFORCES that we are not going to mutate the underlying values of the pointer
TextureData load_image_as_texture(const char *image_path) {
    int width, height, channels;
    unsigned char *data = stbi_load(image_path, &width, &height, &channels, 4); // force RGBA
    if (!data) {
        fprintf(stderr, "Failed to load image \"%s\"!\n", image_path);
        // This return type is called "compound literals"
        return (TextureData){
            .valid = false
        };
    }

    printf("Image %s: width = %d, height = %d, channels = %d\n", image_path, width, height, channels);

    // Load the image data as a OpenGL texture!!
    GLuint texture;
    glGenTextures(1, &texture);
    glBindTexture(GL_TEXTURE_2D, texture);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, data);

    stbi_image_free(data);

    // Originally I used malloc to allocate the TextureData
    // Claude however recommended to use value by copy because the TextureData struct is so smol that it doesn't matter
    // TextureData* textureData = malloc(sizeof(TextureData));
    // textureData->textureId = texture;
    // textureData->width = width;
    // textureData->height = height;

    // This return type is called "compound literals"
    return (TextureData){
        .textureId = texture,
        .width = width,
        .height = height,
        .valid = true
    };
}

void save_framebuffer_to_png(GLFWwindow *window, const char *filename) {
    int width, height;
    glfwGetFramebufferSize(window, &width, &height);

    // 3 channels (RGB), use 4 for RGBA
    GLubyte *pixels = (GLubyte *) malloc(width * height * 3);

    glPixelStorei(GL_PACK_ALIGNMENT, 1);
    glReadPixels(0, 0, width, height, GL_RGB, GL_UNSIGNED_BYTE, pixels);

    // OpenGL reads bottom-to-top, PNG expects top-to-bottom — flip vertically
    int stride = width * 3;
    GLubyte *flipped = (GLubyte *) malloc(width * height * 3);
    for (int y = 0; y < height; y++) {
        memcpy(flipped + y * stride, pixels + (height - 1 - y) * stride, stride);
    }

    stbi_write_png(filename, width, height, 3, flipped, stride);

    free(pixels);
    free(flipped);
}

// This Matrix code was made by Claude
// xoxo claude
// (we really need to use a PROPER math library for this, but for now, this will suffice)
// Once again I shall show mercy, but no more.
// A simple 4x4 matrix stored column-major
typedef struct {
    float m[16];
} Matrix4f;

Matrix4f mat4_identity(void) {
    Matrix4f result = {0};
    result.m[0] = 1.0f;
    result.m[5] = 1.0f;
    result.m[10] = 1.0f;
    result.m[15] = 1.0f;
    return result;
}

Matrix4f mat4_multiply(Matrix4f a, Matrix4f b) {
    Matrix4f result = {0};
    for (int col = 0; col < 4; col++)
        for (int row = 0; row < 4; row++)
            for (int k = 0; k < 4; k++)
                result.m[col * 4 + row] += a.m[k * 4 + row] * b.m[col * 4 + k];
    return result;
}

Matrix4f mat4_translate(float x, float y) {
    Matrix4f m = mat4_identity();
    m.m[12] = x;
    m.m[13] = y;
    return m;
}

Matrix4f mat4_rotate_z(float angle_rad) {
    Matrix4f m = mat4_identity();
    float c = cosf(angle_rad);
    float s = sinf(angle_rad);
    m.m[0] = c;
    m.m[1] = s;
    m.m[4] = -s;
    m.m[5] = c;
    return m;
}

Matrix4f mat4_scale(float sx, float sy) {
    Matrix4f m = mat4_identity();
    m.m[0] = sx;
    m.m[5] = sy;
    return m;
}

Matrix4f mat4_ortho(float left, float right, float bottom, float top, float near, float far) {
    Matrix4f m = {0};
    m.m[0] = 2.0f / (right - left);
    m.m[5] = 2.0f / (top - bottom);
    m.m[10] = -2.0f / (far - near);
    m.m[12] = -(right + left) / (right - left);
    m.m[13] = -(top + bottom) / (top - bottom);
    m.m[14] = -(far + near) / (far - near);
    m.m[15] = 1.0f;
    return m;
}

int main(void) {
    /* Initialize the library */
    if (!glfwInit())
        return -1;

    // Request OpenGL 3.3 Core
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
#ifdef __APPLE__
    glfwWindowHint(GLFW_OPENGL_FORWARD_COMPAT, GL_TRUE);
#endif

    /* Create a windowed mode window and its OpenGL context */
    GLFWwindow *window = glfwCreateWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "Hello World", NULL, NULL);
    if (!window) {
        glfwTerminate();
        return -1;
    }

    /* Make the window's context current */
    glfwMakeContextCurrent(window);

    // Load GL function pointers with GLAD
    if (!gladLoadGLLoader((GLADloadproc) glfwGetProcAddress)) {
        fprintf(stderr, "Failed to initialize GLAD\n");
        return -1;
    }

    // ---------- Create shader program ----------
    GLuint program = create_program_from_file("simple.vsh", "simple.fsh");

    GLint proj_loc = glGetUniformLocation(program, "uProjection");
    GLint uModelLocation = glGetUniformLocation(program, "uModel");
    GLint targetColorLoc = glGetUniformLocation(program, "uTargetColor");
    GLint uTextureLoc = glGetUniformLocation(program, "uTexture");

    printf("proj_loc = %d, uModelLocation = %d\n", proj_loc, uModelLocation);

    // ---------- Set up VAO/VBO for a quad (2 triangles) ----------
    GLuint VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    // 6 vertices × 4 floats each (x, y, u, v)
    glBufferData(GL_ARRAY_BUFFER, sizeof(float) * 24, NULL, GL_STATIC_DRAW);

    // Position attribute (location = 0)
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void *) 0);
    glEnableVertexAttribArray(0);

    // Texture coord attribute (location = 1)
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void *) (2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);

    Mesh mesh = {
        .vao = VAO,
        .vbo = VBO
    };

    // Two triangles forming a quad
    // Originally Claude decided that it was a good idea:tm: to ALWAYS RESUBMIT THE VERTEX DATA on EVERY frame
    // So I've changed to use a proper model matrix :3
    float vertices[] = {
        //  pos                          texcoord
        0.0f, 0.0f, 0.0f, 1.0f,
        SPRITE_SIZE, 0.0f, 1.0f, 1.0f,
        SPRITE_SIZE, SPRITE_SIZE, 1.0f, 0.0f, // triangle 1

        SPRITE_SIZE, SPRITE_SIZE, 1.0f, 0.0f,
        0.0f, SPRITE_SIZE, 0.0f, 0.0f,
        0.0f, 0.0f, 0.0f, 1.0f, // triangle 2
    };

    // Upload new vertex data
    glBindBuffer(GL_ARRAY_BUFFER, mesh.vbo);
    glBufferSubData(GL_ARRAY_BUFFER, 0, sizeof(vertices), vertices);
    glBindBuffer(GL_ARRAY_BUFFER, 0);

    TextureData lorittaTexture = load_image_as_texture("loritta.png");
    if (!lorittaTexture.valid) {
        printf("Failed to load texture!");
        glfwTerminate();
        return 1;
    }

    // ---------- Projection matrix ----------
    Matrix4f projection = mat4_ortho(0.0f, WINDOW_WIDTH, 0.0f, WINDOW_HEIGHT, -1.0f, 1.0f);

    glfwSetKeyCallback(window, key_callback);

    glfwSetCursorPosCallback(window, cursor_callback);
    glfwSetMouseButtonCallback(window, mouse_button_callback);

    glClearColor(1.0f, 0.0f, 0.0f, 1.0f);

    int frame = 0;
    // We use -1000.0 toforce a screenshot to be taken
    double lastScreenshotedAt = -1000.0;

    int currentEntityIdx = 0;
    LorittaEntity entities[1024];

    bool createdEntityButHasNotReleasedTheButtonYet = false;

    /* Loop until the user closes the window */
    while (!glfwWindowShouldClose(window)) {
        /* Render here */
        glClear(GL_COLOR_BUFFER_BIT);

        // printf("cursor is at %f, %f\n", mouse.mouse_x, mouse.mouse_y);

        // Draw
        for (int i = 0; i < GLFW_MOUSE_BUTTON_LAST; i++) {
            if (mouse.held_buttons[i])
                printf("Is %d held? %d\n", i, mouse.held_buttons[i]);
        }

        glUseProgram(program);
        glUniformMatrix4fv(proj_loc, 1, GL_FALSE, projection.m);
        glBindTexture(GL_TEXTURE_2D, lorittaTexture.textureId);
        glUniform1i(uTextureLoc, 0);

        // Click to create a "sticky" entity
        if (mouse.held_buttons[GLFW_MOUSE_BUTTON_1]) {
            if (currentEntityIdx != 1024) {
                if (!createdEntityButHasNotReleasedTheButtonYet) {
                    createdEntityButHasNotReleasedTheButtonYet = true;
                    printf("Creating entity...\n");
                    entities[currentEntityIdx] = (LorittaEntity){
                        .x = mouse.mouse_x,
                        .y = mouse.mouse_y - SPRITE_SIZE
                    };
                    currentEntityIdx++;
                }
            } else {
                printf("Too many entities!\n");
            }
        } else {
            createdEntityButHasNotReleasedTheButtonYet = false;
        }

        // Render all "sticky" entities
        glUniform4f(targetColorLoc, 1.0f, 1.0f, 1.0f, 1.0f);

        int i = 0;
        while (i != currentEntityIdx) {
            // There are two ways to handle this:
            // 1. Get teh struct from the array, set it again back to the array after
            // 2. Getting it as a pointer
            // We'll do the second one because it is more "correct"
            // & = "address of"
            LorittaEntity* entity = &entities[i];

            // We'll also process game logic (physics) here
            // It is a bit wonky because it is synched to the monitor's refresh rate, but hey, nothing is perfect

            entity->gravity += 1.0f;

            entity->y -= entity->gravity * 0.1f;
            if (0 > entity->y) {
                entity->gravity = 0.0f;
                entity->y = 0;
            }

            {
                Matrix4f modelMatrix = mat4_translate(entity->x, entity->y);
                glUniformMatrix4fv(uModelLocation, 1, GL_FALSE, modelMatrix.m);
                draw_mesh(&mesh);
            }

            i++;
        }

        if (createdEntityButHasNotReleasedTheButtonYet) {
            // Let's also set a highlight color when it is clicked
            glUniform4f(targetColorLoc, 2.0f, 2.0f, 2.0f, 1.0f);
        }

        {
            Matrix4f modelMatrix = mat4_translate(mouse.mouse_x, mouse.mouse_y - SPRITE_SIZE);
            glUniformMatrix4fv(uModelLocation, 1, GL_FALSE, modelMatrix.m);
            draw_mesh(&mesh);
        }

        // Save the current framebuffer to a file every 960 frames!
        double diff = glfwGetTime() - lastScreenshotedAt;
        if (diff >= 2.5) {
            // This is how we would do normally
            // char buffer[16];
            // snprintf is like printf, but stores the result to a char buffer
            // snprintf(buffer, sizeof(buffer), "file_%d.png", frame);
            //
            // But I want to know how can we dynamically allocate the buffer based on the length of the argument!]

            // To do that, first we measure (NULL makes it write nothing)
            int len = snprintf(NULL, 0, "file_%d.png", frame);

            // Now we allocate +1 for the null)
            char *buffer = malloc(len + 1);

            // Write for realsies
            snprintf(buffer, len + 1, "file_%d.png", frame);

            save_framebuffer_to_png(window, buffer);
            printf("Saved framebuffer to %s\n", buffer);

            free(buffer); // Free the created buffer

            lastScreenshotedAt = glfwGetTime();
        }

        glfwSwapBuffers(window);
        glfwPollEvents();

        frame++;
    }

    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteProgram(program);
    glDeleteTextures(1, &lorittaTexture.textureId);
    glfwTerminate();
    return 0;
}
