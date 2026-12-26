#include <glad.h>
#include <GLFW/glfw3.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define MAX_VERTICES 800000
#define PI 3.14159265358979323846f
enum { CIRCLE = 30 ,SQUARE = 4, TRIANGLE = 3, PENTAGON = 5 };
static int WIN_W = 800, WIN_H = 600;

// Each vertex is (x, y, r, g, b) in math coordinates
typedef struct {
    float x, y,z;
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
    float aspect = (float)WIN_W / (float)WIN_H;
    return (Vec2){ 
        (P.x / P.z) / aspect, 
        P.y / P.z 
    };
}
void bounce_in_screen(Body *b) {
    float aspect = (float)WIN_W / (float)WIN_H;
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

float random_f(float min, float max) {
    float scale = (float)rand() / (float)RAND_MAX; // [0.0, 1.0]
    return min + scale * (max - min);              // [min, max]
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
    float aspect = (float)WIN_W / (float)WIN_H;
    drawLine((Vec3){-aspect,  0.0f, z}, (Vec3){aspect, 0.0f, z}, 0.005f, 0.15f, 0.15f, 0.15f);
    drawLine((Vec3){   0.0f, -1.0f, z}, (Vec3){  0.0f, 1.0f, z}, 0.005f, 0.15f, 0.15f, 0.15f);
}


void drawLine(Vec3 p, Vec3 q, float thickness, float r, float g, float b) {
    if (vertex_count + 6 > MAX_VERTICES) return;

    Vec2 p1 = project(p);
    Vec2 p2 = project(q);

    float aspect = (float)WIN_W / (float)WIN_H;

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
void drawShapeFilled(Vec3 centre, float radius, int segments, float r, float g, float b) {
    if (segments < 3 || vertex_count + segments * 3 > MAX_VERTICES) return;

    float z = (centre.z < 0.01f) ? 0.01f : centre.z;
    float aspect = (float)WIN_W / (float)WIN_H;

    // Precompute projection scale once (since z is constant for the whole shape)
    float inv_zx = 1.0f / (z * aspect);
    float inv_zy = 1.0f / z;

    float cx = centre.x * inv_zx;
    float cy = centre.y * inv_zy;

    // Step angle and rotation matrix constants (only trig calls in the entire function)
    float step = (2.0f * PI) / segments;
    float cos_step = cosf(step);
    float sin_step = sinf(step);

    // Align bottom edge flat for any regular n-gon
    float start_angle = -PI * 0.5f - (PI / segments);

    // Initial offset vector on the circle in world space
    float rx = cosf(start_angle) * radius;
    float ry = sinf(start_angle) * radius;

    // Previous projected vertex
    float prev_x = cx + rx * inv_zx;
    float prev_y = cy + ry * inv_zy;

    for (int i = 0; i < segments; i++) {
        // Rotate offset vector by one step
        float next_rx = rx * cos_step - ry * sin_step;
        float next_ry = rx * sin_step + ry * cos_step;
        rx = next_rx;
        ry = next_ry;

        // Current projected vertex
        float curr_x = cx + rx * inv_zx;
        float curr_y = cy + ry * inv_zy;

        vertices[vertex_count++] = (Vertex){cx,     cy,     r, g, b};
        vertices[vertex_count++] = (Vertex){prev_x, prev_y, r, g, b};
        vertices[vertex_count++] = (Vertex){curr_x, curr_y, r, g, b};

        prev_x = curr_x;
        prev_y = curr_y;
    }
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
    WIN_W = w;
    WIN_H = h;
    glViewport(0, 0, w, h);
}
void whichGPU(void){
    printf("Renderer: %s\n", glGetString(GL_RENDERER));
    printf("Vendor:   %s\n", glGetString(GL_VENDOR));
    printf("Version:  %s\n", glGetString(GL_VERSION));
}
float dist(Vec3 a,Vec3 b){
    float x = (b.x - a.x);
    float y = (b.y - a.y);
    float z = (b.z - a.z);
    return sqrt(x*x + y*y +z*z);
}
int main(void) {
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    //glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

    GLFWwindow* window = glfwCreateWindow(WIN_W, WIN_H, "Math Engine", NULL, NULL);
    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);
    gladLoadGLLoader((GLADloadproc)glfwGetProcAddress);

    glfwGetFramebufferSize(window, &WIN_W, &WIN_H);
    glViewport(0, 0, WIN_W, WIN_H);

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

    // verify im using the GPU
    whichGPU();
    // ----------------------------------------------------------------------------- //
    double last_time = glfwGetTime();
    int MAX_BALLS = 20;
    Body bodies[MAX_BALLS]; 
    for(int i = 0; i < MAX_BALLS; i++){
	bodies[i].pos = (Vec3){random_f(-3.0f,3.0f),random_f(-2.0f,3.0f),0.5f};
	bodies[i].vel = (Vec3){random_f(-0.3f,0.95f),random_f(0.3f,0.95f),0.0f};
	bodies[i].radius = 0.10;
	bodies[i].r = random_f(0.3f,0.9f);
	bodies[i].g = random_f(0.3f,0.9f);
	bodies[i].b = random_f(0.3f,0.9f);
    }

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
        glClearColor(0.06f, 0.06f, 0.06f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT);

        // 1. Clear array
        clearLines();
        drawAxis();           
        // 2. Do ALL math & drawing here in C

        bodies[0].pos.x += bodies[0].vel.x * dt;
        bodies[0].pos.y += bodies[0].vel.y * dt;
        bounce_in_screen(&bodies[0]); 
        drawShapeFilled(bodies[0].pos, bodies[0].radius, CIRCLE, bodies[0].r, bodies[0].g, bodies[0].b);

	bodies[8].pos.x += bodies[8].vel.x * dt;
        bodies[8].pos.y += bodies[8].vel.y * dt;
        bounce_in_screen(&bodies[8]); 
        drawShapeFilled(bodies[8].pos, bodies[8].radius, CIRCLE, bodies[8].r, bodies[8].g, bodies[8].b);
	
	// check if they are intersecting
	if(dist(bodies[0].pos,bodies[8].pos) < bodies[8].radius + bodies[0].radius){
	    bodies[0].r = 0.9f;
	    bodies[0].g = 0.9f;
	    bodies[0].b = 0.9f;
	}else{
	    bodies[0].r = 0.9f;
	    bodies[0].g = 0.1f;
	    bodies[0].b = 0.2f;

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

