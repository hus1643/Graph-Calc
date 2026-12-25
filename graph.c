#include <glad.h>
#include <GLFW/glfw3.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define MAX_VERTICES 200000
#define PI 3.14159265358979323846f
#define  CIRCLE 25
// Camera / coordinate space (edit freely in C)
//static float cam_scale = 50.0f; // pixels per math unit
static int win_w = 800, win_h = 600;

// Each vertex is (x, y, r, g, b) in math coordinates
typedef struct {
    float x, y;
    float r, g, b;
} Vertex;
typedef struct Vec2{
    float x;
    float y;
}Vec2;

typedef struct Vec3{
    float x;
    float y;
    float z;
}Vec3;

typedef struct {
    Vec3 pos;
    Vec3 vel;
    float radius;
    float r, g, b;
} Body;

void drawShapeFilled(Vec3 centre, float radius, int segments, float r, float g, float b);
void drawLine(Vec3 p, Vec3 q, float thickness, float r, float g, float b);
Vec3 vec3Add(Vec3 P, Vec3 Q){
    return (Vec3){P.x + Q.x,P.y+Q.y,P.z+Q.z};
}
Vec2 project(Vec3 P) {
    if (P.z < 0.01f) P.z = 0.01f;
    float aspect = (float)win_w / (float)win_h;
    return (Vec2){ 
        (P.x / P.z) / aspect, 
        P.y / P.z 
    };
}
void bounce_in_screen(Body *b) {
    float aspect = (float)win_w / (float)win_h;
    float max_x = aspect * b->pos.z;
    float max_y = b->pos.z;

    if (b->pos.x + b->radius >= max_x) {
        b->pos.x = max_x - b->radius;
        b->vel.x = -fabsf(b->vel.x);
    } else if (b->pos.x - b->radius <= -max_x) {
        b->pos.x = -max_x + b->radius;
        b->vel.x = fabsf(b->vel.x);
    }

    if (b->pos.y + b->radius >= max_y) {
        b->pos.y = max_y - b->radius;
        b->vel.y = -fabsf(b->vel.y);
    } else if (b->pos.y - b->radius <= -max_y) {
        b->pos.y = -max_y + b->radius;
        b->vel.y = fabsf(b->vel.y);
    }
}
static Vertex vertices[MAX_VERTICES];
static int vertex_count = 0;

// --- C Drawing Helpers ---
void clearLines(void) {
    vertex_count = 0;
}
// specify thikness of the borders
void drawShape(Vec3 centre, float radius, int segments, float thickness, float r, float g, float b) {
    float angleOffset = (segments % 2 == 0) ? (PI / 4.0f) : (PI / 2.0f);

    for (int i = 0; i < segments; i++) {
        float a1 = (2.0f * PI * i) / segments + angleOffset;
        float a2 = (2.0f * PI * (i + 1)) / segments + angleOffset;

        Vec3 p1 = {
            centre.x + cosf(a1) * radius,
            centre.y + sinf(a1) * radius,
            centre.z
        };
        Vec3 p2 = {
            centre.x + cosf(a2) * radius,
            centre.y + sinf(a2) * radius,
            centre.z
        };

        drawLine(p1, p2, thickness, r, g, b);
    }
}

Vec3 rotateY(Vec3 centre, Vec3 p, float angle) {
    float c = cosf(angle);
    float s = sinf(angle);

    Vec3 w = {
        p.x - centre.x,
        p.y - centre.y,
        p.z - centre.z
    };

    Vec3 t = {
         w.x * c + w.z * s,
         w.y,
        -w.x * s + w.z * c
    };

    return (Vec3){
        t.x + centre.x,
        t.y + centre.y,
        t.z + centre.z
    };
}
void drawAxis(void) {
    float z = 1.0f;
    float aspect = (float)win_w / (float)win_h;
    drawLine((Vec3){-aspect,  0.0f, z}, (Vec3){aspect, 0.0f, z}, 0.005f, 0.15f, 0.15f, 0.15f);
    drawLine((Vec3){   0.0f, -1.0f, z}, (Vec3){  0.0f, 1.0f, z}, 0.005f, 0.15f, 0.15f, 0.15f);
}


void drawLine(Vec3 p, Vec3 q, float thickness, float r, float g, float b) {
    if (vertex_count + 6 > MAX_VERTICES) return;

    Vec2 p1 = project(p);
    Vec2 p2 = project(q);

    float aspect = (float)win_w / (float)win_h;

    // Direction in aspect-corrected space so thickness is uniform at all angles
    float dx = (p2.x - p1.x) * aspect;
    float dy =  p2.y - p1.y;
    float len = sqrtf(dx * dx + dy * dy);
    if (len < 1e-6f) return;

    float nx = (-dy / len) * (thickness * 0.5f);
    float ny = ( dx / len) * (thickness * 0.5f);

    // Undo aspect scaling on X when stepping back into NDC
    nx /= aspect;

    Vec2 v1 = {p1.x + nx, p1.y + ny};
    Vec2 v2 = {p1.x - nx, p1.y - ny};
    Vec2 v3 = {p2.x + nx, p2.y + ny};
    Vec2 v4 = {p2.x - nx, p2.y - ny};

    // Triangle 1
    vertices[vertex_count++] = (Vertex){v1.x, v1.y, r, g, b};
    vertices[vertex_count++] = (Vertex){v2.x, v2.y, r, g, b};
    vertices[vertex_count++] = (Vertex){v3.x, v3.y, r, g, b};
    // Triangle 2
    vertices[vertex_count++] = (Vertex){v2.x, v2.y, r, g, b};
    vertices[vertex_count++] = (Vertex){v4.x, v4.y, r, g, b};
    vertices[vertex_count++] = (Vertex){v3.x, v3.y, r, g, b};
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
    //glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

    GLFWwindow* window = glfwCreateWindow(win_w, win_h, "Math Engine", NULL, NULL);
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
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
    Body bodies[] = {
        { { 0.7f, -0.8f, 1.5f}, { 1.2f, 1.0f, 0.0f}, .radius = 0.2f, 0.6f, 0.2f, 0.8f },
        { {-0.5f,  0.5f, 2.0f}, {-0.9f, 1.1f, 0.0f}, .radius = 0.2f, 0.2f, 0.2f, 0.8f },
    };
    int count = sizeof(bodies) / sizeof(bodies[0]);


    Vec3 C = {0.0f,0.0f,2.0f};
    Vec3 P = {0.0f,0.1f,1.0f};
    float radius = 0.2f;

    float angle = 1.0f;
    // Render loop
    while (!glfwWindowShouldClose(window)) {
        double now = glfwGetTime();
        float dt = (float)(now - last_time);
        last_time = now;
        if (dt > 0.05f)
            dt = 0.05f;
        if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
            glfwSetWindowShouldClose(window, GLFW_TRUE);
        }
        glClearColor(0.96f, 0.96f, 0.96f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        // 1. Clear array
        clearLines();
        drawAxis();
        for (int i = 0; i < count; i++) {
            bodies[i].pos.x += bodies[i].vel.x * dt;
            bodies[i].pos.y += bodies[i].vel.y * dt;
            bounce_in_screen(&bodies[i]);

            drawShapeFilled(bodies[i].pos, bodies[i].radius, CIRCLE,
                bodies[i].r, bodies[i].g, bodies[i].b);
        }
            
        // 2. Do ALL math & drawing here in C
        Vec3 rotP = rotateY(C, P, angle += 1.0f * dt);

        if (rotP.z > C.z) {
            // P is behind C: draw P first, then C on top
            drawShapeFilled(rotP, radius, CIRCLE, 0.77f, 0.1f, 0.3f);
            drawShapeFilled(C, radius, CIRCLE, 0.17f, 0.8f, 0.3f);
        } else {
            // P is in front of C: draw C first, then P on top
            drawShapeFilled(C, radius, CIRCLE, 0.17f, 0.8f, 0.3f);
            drawShapeFilled(rotP, radius, CIRCLE, 0.77f, 0.1f, 0.3f);
        }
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

void drawShapeFilled(Vec3 centre, float radius, int segments, float r, float g, float b) {
    if (vertex_count + segments * 3 > MAX_VERTICES) return;
    float angleOffset = -PI/2;
    Vec2 projected_centre = project(centre);

    for (int i = 0; i < segments; i++) {
        float a1 = (2.0f * PI * i) / segments;
        float a2 = (2.0f * PI * (i + 1)) / segments;
        Vec3 p1 = {
            centre.x + cosf(a1+angleOffset) * radius, 
            centre.y + sinf(a1+angleOffset) * radius,
            centre.z
        };
        Vec3 p2 = {
            centre.x + cosf(a2+angleOffset) * radius, 
            centre.y + sinf(a2+angleOffset) * radius,
            centre.z
        };
        Vec2 q1 = project(p1);
        Vec2 q2 = project(p2);
        vertices[vertex_count++] = (Vertex){projected_centre.x, projected_centre.y, r, g, b};
        vertices[vertex_count++] = (Vertex){q1.x, q1.y, r, g, b};
        vertices[vertex_count++] = (Vertex){q2.x, q2.y, r, g, b};
    }
}
