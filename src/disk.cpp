#include <cmath>
#include <GL/glew.h>
#include <GLFW/glfw3.h>
#include <cstdio>
#include "physics.h"

const char* vsSrc = R"(
#version 330 core
layout(location = 0) in vec2 pos;
void main() {gl_Position = vec4(pos, 0.0, 1.0);}  //pos.x, pos.y,0,1
)";

const char* fsSrc = R"(
#version 330 core

uniform vec2 resolution;
uniform vec3 camPos;
uniform vec3 ballPos;
uniform float ballR;
uniform float time;
uniform float uiB;      
uniform float uiV;      
uniform int   uiHover;   
out vec4 FragColor;
//random patterns
float hash(vec3 c){return fract(sin(dot(c,vec3(13.9891,78.211,49.669)))*43769.6767);}
float noise(vec3 x){ vec3 i = floor(x);vec3 f = fract(x); f = f*f*(3.0 - 2.0 * f);
float a = mix(hash(i + vec3(0.0,0.0,0.0)), hash(i + vec3(1.0,0.0,0.0)), f.x); 
float b = mix(hash(i + vec3(0.0,1.0,0.0)), hash(i + vec3(1.0,1.0,0.0)), f.x);  
float c = mix(hash(i + vec3(0.0,0.0,1.0)), hash(i + vec3(1.0,0.0,1.0)), f.x);  // blend pairs along x 
float d = mix(hash(i + vec3(0.0,1.0,1.0)), hash(i + vec3(1.0,1.0,1.0)), f.x);
return mix(mix(a,b,f.y), mix(c,d,f.y),f.z); // first along y , then z 
}

float fbm (vec3 x){ float v = 0.0; float amp = 0.5;
for(int i = 0; i < 5; i++){
v += amp * noise(x);
x *= 2.0;
amp *= 0.5;
}
return v;
}

vec3 starLayer(vec3 d, float scale){
vec3 g = d*scale;
vec3 cell = floor(g);
vec3 f = fract(g);
float rnd = hash(cell);
if(rnd < 0.97) return vec3(0.0);
vec3 spot = 0.25 + 0.5 * vec3(hash(cell+1.0), hash(cell+2.0),hash(cell+3.0));
float dist = length(f-spot);
float bright = pow((rnd-0.97)/0.03, 4.0);
float th = hash(cell + 4.0);                               
vec3 tint = th < 0.3 ? vec3(1.0, 0.5, 0.2)               
          : th < 0.7 ? vec3(1.0, 0.95, 0.85)              
          :            vec3(0.45, 0.65, 1.0);            
return tint * bright * 2.5 * exp(-dist*dist*30.0);       
}

vec3 sky(vec3 d){
float n = fbm(d * 3.0);
float k = dot(d, normalize(vec3(0.4,1.0,0.3)));
float band = exp(-k*k*6.0);
vec3 gas = mix(vec3(0.05, 0.03, 0.1), vec3(0.25, 0.12, 0.05), n);
vec3 col = gas*n*n*(0.15+0.85*band)*1.5;
col+= starLayer(d, 70.0);
col+= starLayer(d, 180.0)*0.6;
return col;
}

vec3 spin(vec3 q){
float a = time*0.7;   // 2 diff axis a,b  .. look like tumbling
float c = cos(a), s =sin(a);
q = vec3(c* q.x + s*q.z, q.y ,-s*q.x + c* q.z);
float b = time*0.4;
c = cos(b); s = sin(b);
q= vec3(q.x, c*q.y - s*q.z, s*q.y + c*q.z);
return q; //rotated by a then by b 
}

float rockDist(vec3 q){
q= spin(q);
vec3 d = normalize(q);
float lumps = fbm(d * 1.5+7.0);
float bumps = noise(d*9.0);
float radius = ballR*(0.4 + 1.2 * lumps + 0.08*bumps);
vec3 stretch = vec3(1.4, 0.8,0.9);
return length(q/stretch) - radius;
}

vec3 rockNormal(vec3 q){
vec2 e = vec2(0.01, 0.0);
return normalize(vec3(
rockDist(q+e.xyy)-rockDist(q-e.xyy), rockDist(q+e.yxy)-rockDist(q-e.yxy), rockDist(q+e.yyx)-rockDist(q-e.yyx)));
}

const int gA=0x69F99, gB=0xE9E9E, gC=0x78887, gD=0xE999E, gE=0xF8E8F, gH=0x99F99,
          gI=0x72227, gK=0x9ACA9, gL=0x8888F, gM=0x9FF99, gO=0x69996, gP=0xE9E88,
          gR=0xE9EA9, gS=0x7861E, gT=0x72222, gU=0x99996, gW=0x99FF9;

float glyph(vec2 q, vec2 pos, int g) {
    ivec2 c = ivec2(floor((q - pos) / 2.0));
    if (c.x < 0 || c.x > 3 || c.y < 0 || c.y > 4) return 0.0;
    return float((g >> (c.y * 4 + 3 - c.x)) & 1);
}

float word(vec2 q, vec2 pos, int w[6]) {
    float on = 0.0;
    for (int i = 0; i < 6; i++)
        on = max(on, glyph(q, pos + vec2(10.0 * float(i), 0.0), w[i]));
    return on;
}

vec4 ui(vec2 q) {
    float t = 0.0;
    t = max(t, word(q, vec2(16.0,  19.0), int[6](gI, gM, gP, gA, gC, gT)));
    t = max(t, word(q, vec2(16.0,  41.0), int[6](gS, gP, gE, gE, gD, 0)));
    t = max(t, word(q, vec2(40.0,  71.0), int[6](gT, gH, gR, gO, gW, 0)));
    t = max(t, word(q, vec2(40.0,  93.0), int[6](gB, gR, gA, gK, gE, 0)));
    t = max(t, word(q, vec2(40.0, 115.0), int[6](gT, gH, gR, gU, gS, gT)));
    t = max(t, word(q, vec2(40.0, 137.0), int[6](gC, gL, gO, gS, gE, 0)));
    if (t > 0.0) return vec4(vec3(0.92), 0.85);

    for (int k = 0; k < 2; k++) {
        float y  = 24.0 + 22.0 * float(k);
        float kx = mix(90.0, 210.0, clamp(k == 0 ? uiB : uiV, 0.0, 1.0));
        if (length(q - vec2(kx, y)) < 5.0) return vec4(1.0);
        if (q.x > 90.0 && q.x < 210.0 && abs(q.y - y) < 1.0)
            return vec4(1.0, 1.0, 1.0, q.x < kx ? 0.8 : 0.25);
    }

    for (int i = 0; i < 4; i++) {
        vec2 u = (q - vec2(16.0, 68.0 + 22.0 * float(i))) / 16.0;
        if (u.x < 0.0 || u.x > 1.0 || u.y < 0.0 || u.y > 1.0) continue;
        float tR = (u.x - 0.3) / 0.45;
        float tD = (0.75 - u.y) / 0.45;
        float tU = (u.y - 0.3) / 0.45;
        bool icon = false;
        if (i == 0) icon = tR >= 0.0 && tR <= 1.0 && abs(u.y - 0.5) < 0.25 * (1.0 - tR);
        if (i == 1) icon = tD >= 0.0 && tD <= 1.0 && abs(u.x - 0.5) < 0.25 * (1.0 - tD);
        if (i == 2) icon = tU >= 0.0 && tU <= 1.0 && abs(u.x - 0.5) < 0.25 * (1.0 - tU);
        if (i == 3) icon = abs(length(u - 0.5) - 0.25) < 0.08;
        if (icon) return vec4(1.0, 1.0, 1.0, 0.9);
        return vec4(vec3(1.0), i == uiHover ? 0.25 : 0.08);
    }
    return vec4(0.0);
}

vec3 shade(vec2 fc){
vec2 p = fc / resolution *2.0 - 1.0;
p.x *= resolution.x / resolution.y;
vec3 forward = normalize(vec3(0.0) - camPos);
vec3 right = normalize(cross(forward, vec3(0.0,1.0,0.0)));
vec3 up = cross(right, forward);
float fov = clamp(12.0 / length(camPos), 1.0, 2.5);        
vec3 dir = normalize(forward + fov * (p.x*right + p.y*up));   
vec3 pos = camPos;
vec3 vel = dir;
vec3 h = cross(pos, vel);
float L2 = dot(h,h);
bool captured = false;
vec3 light = vec3(0.0);
float trans = 1.0;
float minR = 100.0;                
for(int i = 0; i < 600; i++){
float r = length(pos);
minR = min(minR, r);
float dBall = length(pos - ballPos) - 2.4*ballR;
if(dBall < 0.0) dBall = rockDist(pos - ballPos);
float dt = min(0.03*r, max(0.5*dBall, 0.02));
if(r < 2.0){captured = true; break;} //inside horizon 
if(r>60.0) break;  //far
vec3 oldPos = pos;
vec3 a = -3.0 * L2 * pos / pow(r, 5.0);
vel+= a*dt;
pos += vel*dt;
if(length(pos- ballPos) < 2.4*ballR && rockDist(pos - ballPos) < 0.0){
vec3 q = pos - ballPos;
vec3 n = rockNormal(q);
vec3 toLight = normalize(-pos);
float lit = max(dot(n, toLight), 0.0);
float spots = noise(spin(q)*4.0);
vec3 rock = vec3(0.42,0.42,0.42)*(0.55+0.9*spots);
vec3 sun = vec3(1.0,0.95,0.9);
light+= trans*rock*(0.02 + 2.2*lit*sun);
trans = 0.0;
break;
}

if(oldPos.y * pos.y < 0.0){
float s = oldPos.y/(oldPos.y - pos.y);vec2 p = gl_FragCoord.xy / resolution *2.0 - 1.0;
vec3 hit = mix(oldPos, pos,s);
float rh = length(hit);
if(rh > 6.0 && rh < 20.0){
float edge = smoothstep(6.0, 7.0, rh)*(1.0 - smoothstep(12.0,20.0,rh));
float phi = atan(hit.z, hit.x) + 8.0 * time / pow(rh, 1.5);         
vec3 sp = vec3(2.0 * cos(phi), 2.0 * sin(phi), 1.5 * rh);           
float streak = (0.3 + 0.9 * smoothstep(0.35, 0.75, fbm(sp))) * (0.8 + 0.2 * sin(rh * 9.0));  
float heat = clamp((20.0-rh)/14.0, 0.0,1.0);
vec3 col = mix(vec3(0.6,0.05,0.0), vec3(1.0,0.12,0.0), heat)*(1.5 + 12.0*heat*heat);
float alpha = 0.85* edge * streak;
vec3 u = normalize(cross(vec3(0.0, 1.0, 0.0), hit));  
float v = sqrt(1.0 / (rh - 2.0));                      
float gam = 1.0 / sqrt(1.0 - v * v);                  
vec3 k = -normalize(vel);                              
float g = sqrt(1.0 - 2.0 / rh) / (gam * (1.0 - v * dot(u, k)));  
       
col *= vec3(g * g, g * g * g, g * g * g * g);         

light += trans * alpha * col;
trans *= 1.0 - alpha;
if(trans < 0.01) break;
}
}
}
vec3 bg = vec3(0.0);
if(!captured){
    vec3 d = normalize(vel);                        
    float ang = time * 0.02;                       
    float c = cos(ang), s = sin(ang);
    d = vec3(c * d.x + s * d.z, d.y, -s * d.x + c * d.z);   
    bg = sky(d);                                   
}
if (!captured) light += trans * vec3(1.0, 0.55, 0.25) * 0.4 * exp(-2.0 * (minR - 3.0));   
vec3 col = light + trans*bg;
col = vec3(1.0) - exp(-col*1.5);
return col;
}
void main(){
    const int N = 1;
    vec3 sum = vec3(0.0);
    for(int i = 0; i < N; i++)
        for(int j = 0; j < N; j++)
            sum += shade(gl_FragCoord.xy + (vec2(float(i), float(j)) + 0.5) / float(N) - 0.5);
    vec3 col = sum / float(N * N);
    vec4 u = ui(gl_FragCoord.xy);
    col = mix(col, u.rgb, u.a);
    FragColor = vec4(col, 1.0);
}


)";

GLuint compile(GLenum type, const char* src){
    GLuint s = glCreateShader(type);
    glShaderSource(s,1,&src,nullptr);
    glCompileShader(s);
    GLint ok;
    glGetShaderiv(s,GL_COMPILE_STATUS, &ok);
    if(!ok){
        char log[512];
        glGetShaderInfoLog(s,512,nullptr, log);
        std::printf("shader err: %s\n", log);
    }
    return s;
}

GLuint makeProgram(const char* vs, const char* fs){
    GLuint v = compile(GL_VERTEX_SHADER, vs);
    GLuint f = compile(GL_FRAGMENT_SHADER, fs);
    GLuint p = glCreateProgram();
    glAttachShader(p,v);
    glAttachShader(p,f);
    glLinkProgram(p);
    return p;
}
Body cam;                                         
void resetCam(double R = 30.0) {
    cam.pos = {0.0, -R};                       
    cam.vel = {std::sqrt(1.0 / (R - 3.0)), 0.0};  
}
double bImpact = 15.0;
double speed   = 0.3;
bool   launch  = false;

void doAction(int a) {                         
    if (a == 0) bImpact -= 1.0;
    if (a == 1) bImpact += 1.0;
    if (a == 2 && speed > 0.06) speed -= 0.05;
    if (a == 3 && speed < 0.94) speed += 0.05;   
    if (a == 4) launch = true;
    if (a == 5) { cam.vel.x *= 0.95; cam.vel.y *= 0.95; }
    if (a == 6) { cam.vel.x *= 1.05; cam.vel.y *= 1.05; }
    if (a == 7) resetCam(8.0);
}

int dragging = -1;                               

void mousePx(GLFWwindow* win, double& px, double& py) {  
    double mx, my;
    glfwGetCursorPos(win, &mx, &my);
    int ww, wh, fw, fh;
    glfwGetWindowSize(win, &ww, &wh);
    glfwGetFramebufferSize(win, &fw, &fh);
    px = mx * fw / ww;
    py = (wh - my) * fh / wh;                       
}

int buttonUnderMouse(GLFWwindow* win) {             
    double px, py;
    mousePx(win, px, py);
    for (int i = 0; i < 4; i++) {
        double y = 68 + 22 * i;                 
        if (px >= 16 && px < 100 && py >= y && py < y + 16) return i;  
    }
    for (int k = 0; k < 2; k++)
        if (px >= 84 && px < 216 && std::fabs(py - (24 + 22 * k)) < 8) return 10 + k;  
    return -1;
}


void onKey(GLFWwindow*, int key, int, int action, int) {
    if (action != GLFW_PRESS && action != GLFW_REPEAT) return;
    if (key == GLFW_KEY_DOWN)  doAction(0);
    if (key == GLFW_KEY_UP)    doAction(1);
    if (key == GLFW_KEY_LEFT)  doAction(2);
    if (key == GLFW_KEY_RIGHT) doAction(3);
    if (key == GLFW_KEY_SPACE) doAction(4);
    if (key == GLFW_KEY_W)     doAction(5);
    if (key == GLFW_KEY_S)     doAction(6);
    if (key == GLFW_KEY_C)     doAction(7);
}

void onMouse(GLFWwindow* win, int button, int action, int) {
    if (button != GLFW_MOUSE_BUTTON_LEFT) return;
    if (action == GLFW_RELEASE) { dragging = -1; return; }  
    int h = buttonUnderMouse(win);
    if (h >= 0 && h <= 3) doAction(4 + h);   
    if (h >= 10) dragging = h - 10;         
}


int main(){
    if(!glfwInit()){std::printf("glfwInit failed\n"); return 1;}
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(800,800, "blackhole", nullptr, nullptr);
    if(window == nullptr){std::printf("window failed\n"); glfwTerminate(); return 1;}
    glfwMakeContextCurrent(window);
    glfwSetKeyCallback(window, onKey); 
    glfwSetMouseButtonCallback(window, onMouse);     


    GLenum err = glewInit();
    if(err != GLEW_OK && err != GLEW_ERROR_NO_GLX_DISPLAY){
        std::printf("glewInit failed: %d\n", int(err));
        return 1;
    }
GLuint prog = makeProgram(vsSrc, fsSrc);
float quad[] = { -1,-1,  1,-1,  1,1,    -1,-1,  1,1,  -1,1 };
GLuint vao, vbo;
glGenVertexArrays(1, &vao);
glGenBuffers(1, &vbo);
glBindVertexArray(vao);
glBindBuffer(GL_ARRAY_BUFFER, vbo);
glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);
glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (void*)0);
glEnableVertexAttribArray(0);

const double startX = 35.0;
Body rock;
rock.pos = {startX, bImpact};
rock.vel = {-speed, 0.0};

bool flying = false;
resetCam();
while (!glfwWindowShouldClose(window)) {
    int w, h;
    glfwGetFramebufferSize(window, &w, &h);
    glViewport(0, 0, w, h);
    glClear(GL_COLOR_BUFFER_BIT);
    glUseProgram(prog);
    glUniform2f(glGetUniformLocation(prog, "resolution"), (float)w, (float)h);
    bool fell = false;
for (int i = 0; i < 50; i++) {                                  
    double cr = std::sqrt(cam.pos.x * cam.pos.x + cam.pos.y * cam.pos.y);
    if (cr < 2.0) { fell = true; break; }                       
    step(cam, grGravity(cam), 0.01);                            
}
double cr = std::sqrt(cam.pos.x * cam.pos.x + cam.pos.y * cam.pos.y);
if (fell) {
    std::printf("You fell into the black hole!\n");
    resetCam();
} else if (cr > 55.0) {                                        
    std::printf("You flew away.\n");
    resetCam();
}
glUniform3f(glGetUniformLocation(prog, "camPos"),
            (float)cam.pos.x, (float)(0.1 * cr), (float)cam.pos.y);   


    if (launch) {                                        
    rock.pos = {startX, bImpact};                     
    rock.vel = {-speed, 0.0};                       
    flying = true;
    launch = false;                               
    }

    if (flying) {
        bool swallowed = false;
            for (int i = 0; i < 40; i++) {                  
                double r = std::sqrt(rock.pos.x * rock.pos.x + rock.pos.y * rock.pos.y);
                if (r < 2.0) { swallowed = true; break; }    
                step(rock, grGravity(rock), 0.01);           
            }
            double r = std::sqrt(rock.pos.x * rock.pos.x + rock.pos.y * rock.pos.y);
            if (swallowed || r > 60.0) {                     
                std::printf("%s  (b = %.1f, v = %.2f)\n",
                    swallowed ? "SWALLOWED" : "escaped", bImpact, speed);
                flying = false;                            
            }
        }

    double Rx = cam.pos.y / cr, Rz = -cam.pos.x / cr;       
float bx = 1000.0f, by = 1000.0f, bz = 1000.0f;           
if (flying) {
    bx = (float)(-rock.pos.x * Rx);                      
    by = (float)( rock.pos.y);                          
    bz = (float)(-rock.pos.x * Rz);
}
glUniform3f(glGetUniformLocation(prog, "ballPos"), bx, by, bz);

if (dragging >= 0) {                                                 
    double px, py;
    mousePx(window, px, py);                                         
    double t = std::fmin(std::fmax((px - 90.0) / 120.0, 0.0), 1.0);   
    if (dragging == 0) bImpact = 30.0 * t;                           
    if (dragging == 1) speed = std::fmin(std::fmax(t, 0.05), 0.9);    
}

glUniform1f(glGetUniformLocation(prog, "uiB"), (float)(bImpact / 30.0));   
glUniform1f(glGetUniformLocation(prog, "uiV"), (float)speed);            
glUniform1i(glGetUniformLocation(prog, "uiHover"), buttonUnderMouse(window)); 

char title[128];
std::snprintf(title, sizeof(title), "blackhole    b = %.0f    v = %.2f    camera r = %.1f", bImpact, speed, cr);
glfwSetWindowTitle(window, title);                   

    glUniform1f(glGetUniformLocation(prog, "ballR"), 1.0f);
    glUniform1f(glGetUniformLocation(prog, "time"), (float)glfwGetTime());
    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES, 0, 6);
    glfwSwapBuffers(window);
    glfwPollEvents();
}
glfwTerminate();
return 0;
}