#include <glad.h>
#include <GLFW/glfw3.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define MAX_VERTICES 200000
#define PI 3.14159265358979323846f
void draw_line(float x1, float y1, float x2, float y2, float thickness, float r, float g, float b);
// Each vertex is (x, y, r, g, b) in math coordinates
typedef struct {
    float x, y;
    float r, g, b;
} Vertex;
typedef struct Vec2
{
    float x;
    float y;
}Vec2;


static Vertex vertices[MAX_VERTICES];
static int vertex_count = 0;

// Camera / coordinate space (edit freely in C)
static float cam_scale = 50.0f; // pixels per math unit
static int win_w = 800, win_h = 600;

// Convert math coords -> OpenGL NDC [-1, 1]
static void math_to_ndc(float mx, float my, float *nx, float *ny) {
    *nx = (mx * cam_scale) / (win_w * 0.5f);
    *ny = (my * cam_scale) / (win_h * 0.5f);
}

// --- C Drawing Helpers ---
void clear_lines(void) {
    vertex_count = 0;
}

void draw_polygon(Vec2 centre, float radius, int segments,float r, float g, float b) {
    float weight = 0.1;
    float angleOffset;
    if(segments % 2 == 0){
        angleOffset = PI/4;
    }else{
        angleOffset = PI/2;
    }
    for (int i = 0; i < segments; i++) {
        float a1 = (2.0f * PI * i) / segments;
        float a2 = (2.0f * PI * (i + 1)) / segments;
        draw_line(
            centre.x + cosf(a1+angleOffset) * radius, centre.y + sinf(a1+angleOffset) * radius,
            centre.x + cosf(a2+angleOffset) * radius, centre.y + sinf(a2+angleOffset) * radius,
            weight,r, g, b
        );
    }
}

void draw_filled_polygon(Vec2 centre, float radius, int segments, float r, float g, float b) {
    if (vertex_count + segments * 3 > MAX_VERTICES) return;

    float ncx, ncy;
    math_to_ndc(centre.x, centre.y, &ncx, &ncy);

    for (int i = 0; i < segments; i++) {
        float a1 = (2.0f * PI * i) / segments;
        float a2 = (2.0f * PI * (i + 1)) / segments;

        float x1, y1, x2, y2;
        math_to_ndc(centre.x + cosf(a1) * radius, centre.y + sinf(a1) * radius, &x1, &y1);
        math_to_ndc(centre.x + cosf(a2) * radius, centre.y + sinf(a2) * radius, &x2, &y2);

        vertices[vertex_count++] = (Vertex){ncx, ncy, r, g, b};
        vertices[vertex_count++] = (Vertex){x1, y1, r, g, b};
        vertices[vertex_count++] = (Vertex){x2, y2, r, g, b};
    }
}
Vec2 rotate(Vec2 Centre, Vec2 p,float angle){
    float c = cosf(angle);
    float s = sinf(angle);
    Vec2 W = {p.x-Centre.x,p.y-Centre.y};
    Vec2 T = {
        W.x * c - W.y * s,
        W.x * s + W.y * c
    };
    return (Vec2){T.x+Centre.x,T.y+Centre.y};
}
void draw_grid(void) {
    float half_w = (win_w * 0.5f) / cam_scale;
    float half_h = (win_h * 0.5f) / cam_scale;
    float weight = 0.05f;
    // Grid lines
    for (int x = (int)floorf(-half_w); x <= (int)ceilf(half_w); x++) {
        draw_line((float)x, -half_h, (float)x, half_h,weight, 0.82f, 0.82f, 0.82f);
    }
    for (int y = (int)floorf(-half_h); y <= (int)ceilf(half_h); y++) {
        draw_line(-half_w, (float)y, half_w, (float)y, weight,0.82f, 0.82f, 0.82f);
    }

    // Axes
    draw_line(-half_w, 0, half_w, 0, weight*1.25,0.15f, 0.15f, 0.15f);
    draw_line(0, -half_h, 0, half_h, weight*1.25,0.15f, 0.15f, 0.15f);
}

void draw_line(float x1, float y1, float x2, float y2, float thickness, float r, float g, float b) {
    if (vertex_count + 6 > MAX_VERTICES) return;

    float dx = x2 - x1;
    float dy = y2 - y1;
    float len = sqrtf(dx * dx + dy * dy);
    if (len < 1e-6f) return;

    // Perpendicular offset (half thickness on each side)
    float nx = (-dy / len) * (thickness * 0.5f);
    float ny = ( dx / len) * (thickness * 0.5f);

    float p1x, p1y, p2x, p2y, p3x, p3y, p4x, p4y;
    math_to_ndc(x1 + nx, y1 + ny, &p1x, &p1y);
    math_to_ndc(x1 - nx, y1 - ny, &p2x, &p2y);
    math_to_ndc(x2 + nx, y2 + ny, &p3x, &p3y);
    math_to_ndc(x2 - nx, y2 - ny, &p4x, &p4y);

    // Triangle 1
    vertices[vertex_count++] = (Vertex){p1x, p1y, r, g, b};
    vertices[vertex_count++] = (Vertex){p2x, p2y, r, g, b};
    vertices[vertex_count++] = (Vertex){p3x, p3y, r, g, b};
    // Triangle 2
    vertices[vertex_count++] = (Vertex){p2x, p2y, r, g, b};
    vertices[vertex_count++] = (Vertex){p4x, p4y, r, g, b};
    vertices[vertex_count++] = (Vertex){p3x, p3y, r, g, b};
}

// --- File loader ---
static char* read_file(const char* path) {
    FILE* f = fopen(path, "rb");
    if (!f) { fprintf(stderr, "Failed to open %s\n", path); return NULL; }
    fseek(f, 0, SEEK_END);
    long len = ftell(f);
    rewind(f);
    char* buf = malloc(len + 1);
    fread(buf, 1, len, f);
    buf[len] = '\0';
    fclose(f);
    return buf;
}

static void framebuffer_size_callback(GLFWwindow* window, int w, int h) {
    (void)window;
    win_w = w;
    win_h = h;
    glViewport(0, 0, w, h);
}

int main(void) {
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(win_w, win_h, "Math Engine", NULL, NULL);
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    gladLoadGLLoader((GLADloadproc)glfwGetProcAddress);

    glfwGetFramebufferSize(window, &win_w, &win_h);
    glViewport(0, 0, win_w, win_h);

    // Compile pass-through shaders once
    char* vs_src = read_file("vertex.glsl");
    char* fs_src = read_file("fragment.glsl");
    if(!vs_src || !fs_src){
	return -1;
    }
    unsigned int vs = glCreateShader(GL_VERTEX_SHADER);
    glShaderSource(vs, 1, (const char**)&vs_src, NULL);
    glCompileShader(vs);
    unsigned int fs = glCreateShader(GL_FRAGMENT_SHADER);
    glShaderSource(fs, 1, (const char**)&fs_src, NULL);
    glCompileShader(fs);
    unsigned int program = glCreateProgram();
    glAttachShader(program, vs);
    glAttachShader(program, fs);
    glLinkProgram(program);
    glDeleteShader(vs);
    glDeleteShader(fs);
    free(vs_src);
    free(fs_src);

    // Setup single dynamic VBO
    unsigned int VAO, VBO;
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), NULL, GL_DYNAMIC_DRAW);

    // Attribute 0: position (x, y)
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
    glEnableVertexAttribArray(0);
    // Attribute 1: color (r, g, b)
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);
    double last_time = glfwGetTime();
    float angle = PI/6;


    Vec2 P = {3.0f,3.0f};
    Vec2 C = {1.0f,1.0f};
    // Render loop
    while (!glfwWindowShouldClose(window)) {
        double now = glfwGetTime();
        float dt = (float)(now - last_time);
        last_time = now;
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
            glfwSetWindowShouldClose(window, GLFW_TRUE);
        }
        glClearColor(0.96f, 0.96f, 0.96f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        // 1. Clear array
        clear_lines();
        draw_grid();
        // 2. Do ALL your math & drawing here in C
        Vec2 t = rotate(C,P,angle+=1.0f*dt);
        draw_filled_polygon(t,1.0f*0.5,100,0.90f,0.14f,0.14f);
        draw_polygon((Vec2){0,0},1.0f,3,0.1,0.3,0.6);
        draw_line(C.x,C.y,t.x,t.y,0.2f,0.5,0.5,0.1);
        //draw_filled_polygon(P.x,P.y,1.0f*0.5,4,0.90f,0.14f,0.14f);
        draw_filled_polygon(C,1.0f*0.5,3,0.20f,0.84f,0.14f);
        
        // 3. Upload & draw in one call
        glUseProgram(program);
        glBindVertexArray(VAO);
        glBindBuffer(GL_ARRAY_BUFFER, VBO);
        glBufferSubData(GL_ARRAY_BUFFER, 0, vertex_count * sizeof(Vertex), vertices);
        glDrawArrays(GL_TRIANGLES, 0, vertex_count);

        glfwSwapBuffers(window);
        glfwPollEvents();
    }

    glDeleteVertexArrays(1, &VAO);
    glDeleteBuffers(1, &VBO);
    glDeleteProgram(program);
    glfwTerminate();
    return 0;
}
