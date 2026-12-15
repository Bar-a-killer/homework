#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string>
#include <utility>
#include <vector>
#include <algorithm>
#include <GL/freeglut.h>
#include <cstring>

#define  PI   3.141592653

#define Step  0.1
#define Gravity  0.02
#define JumpSpeed  0.35
#define Body_R  1.2
#define Floor_Size  50
#define MAX_CHILD  6

GLUquadricObj  *sphere=NULL,*cylind=NULL;

typedef enum { SHAPE_NONE,SHAPE_BOX,SHAPE_SPHERE,SHAPE_CYLINDER } ShapeType;
struct DOF {
    int    enabled;
    float  cur,min,max;
};
enum MaterialType {
    MAT_METAL,
    MAT_PLASTIC,
    MAT_DIFFUSE,
    MAT_EMISSION
};
enum LightType {
    LIGHT_DIRECTIONAL,
    LIGHT_POINT,
    LIGHT_SPOT
};
const float colors[][3] = {
    {1.0f, 1.0f, 1.0f},  // White
    {1.0f, 0.0f, 0.0f},  // Red
    {0.0f, 1.0f, 0.0f},  // Green
    {0.0f, 0.0f, 1.0f},  // Blue
    {1.0f, 1.0f, 0.0f}   // Yellow
};
struct Light {
    GLenum id;
    LightType type;

    bool enabled = true;

    float direction[3] = {0, -1, 0};

    float ambient[4] = {0, 0, 0, 1};
    float diffuse[4] = {1, 1, 1, 1};
    float specular[4] = {1, 1, 1, 1};

    float intensity = 1.0f;

    float cutoff = 25.0f;
    float exponent = 10.0f;

    float constant = 1.0f;
    float linear = 0.0f;
    float quadratic = 0.0f;
    void get_color(float color[4]) const {
        for(int i=0;i<3;i++)
            color[i] = enabled ? diffuse[i]*intensity : 0.0f;

        color[3] = 1.0f;
    }
    int color_index = 0;
    void next_color() {
        color_index = (color_index + 1) % 5;

        for(int i=0;i<3;i++) {
            diffuse[i] = colors[color_index][i];
            specular[i] = colors[color_index][i];
        }
    }
};

struct Node {
    const char   *name;
    float         joint_pos[3];
    DOF           rot[3];
    ShapeType     shape;
    float         shape_off[3];
    float         size[3];
    /* BOX: x,y,z
     * SPHERE: size[0]=radius
       CYLINDER: size[0]=radius, size[1]=length */
    float         color[3];
    std::vector<Node*>  child;
    MaterialType material = MAT_PLASTIC;
    Light *light = nullptr;
};

enum {
    WORLD,FLOOR,AXES,
    OBS_0,OBS_1,OBS_2,OBS_3,OBS_4,OBS_5,OBS_6,OBS_7,
    BALL,ROBOT,
    AXIS_X,AXIS_Y,AXIS_Z,
    PELVIS,TORSO,NECK,HEAD,
    L_SHOULDER,L_ELBOW,L_HAND,
    R_SHOULDER,R_ELBOW,R_HAND,
    L_HIP,L_KNEE,L_FOOT,
    R_HIP,R_KNEE,R_FOOT,
    C_BLAZER,C_SHIRT,C_RIBBON,C_SKIRT,C_COLLAR,
    C_HAIR,C_HAIR_BACK,C_HAIR_LONG,
    C_L_SLEEVE,C_L_CUFF,C_R_SLEEVE,C_R_CUFF,
    C_L_SOCK,C_L_SHOE,C_R_SOCK,C_R_SHOE,
    SUN,
    POINT_LIGHT,
    HEAD_LIGHT,
    N_PARTS
};

Light sun;
Light point_light;
Light head_light;

Node  parts[N_PARTS];

float  &self_ang = parts[ROBOT].rot[1].cur;
/*0 = face +z */
float  *position = parts[ROBOT].joint_pos;

float  fall_speed=0.0;
float  walk_phase=0.0,walk_amp=0.0,jump_amp=0.0;
float  run_amp=0.0,crouch_amp=0.0;
int    walk_dir=1,walk_cnt=0;
int    running=0,crouching=0;
int    posing=0;

#define Ball_R  0.5
int    held=-1;

int width=1000,height=1000;

/*-----Translation and rotations of eye coordinate system---*/

float   u[3][3]={{1.0,0.0,0.0}, {0.0,1.0,0.0}, {0.0,0.0,1.0}};
float   eye[3]={25.0,8.0,60.0};
float   cv = cos(5.0*PI/180.0);
float   sv = sin(5.0*PI/180.0);
float   center[3]={25.0,3.0,25.0};
/*-----Drawing stye
 0:4-windows, 1:x direction, 2:y direction, 3:z-dirtection, 4:perspective
 */
int     style=0;
float   fovy=90.0, ortho_r=30.0;

float   sun_angle = 45.0f;
float   sun_radius = 25.0f;
float   sun_power = 0.9f;
bool    sun_auto = false;

float global_ambient[] = {0.2f,0.2f,0.2f,1.0f};
static const float normals[6][3] = {
    { 0,  0, -1},
    { 0, -1,  0},
    { 1,  0,  0},
    { 0,  0,  1},
    { 0,  1,  0},
    {-1,  0,  0}
};

void make_node(int id  ,const char *name,
               float jx,float jy,float jz,
               ShapeType shape,
               float ox,float oy,float oz,
               float sx,float sy,float sz,
               float r ,float g ,float b ,
               MaterialType material = MAT_PLASTIC,
               Light *light = nullptr) {
    Node  *n = &parts[id];

    n->name = name;
    n->joint_pos[0] = jx;
    n->joint_pos[1] = jy;
    n->joint_pos[2] = jz;
    n->shape = shape;
    n->shape_off[0] = ox;
    n->shape_off[1] = oy;
    n->shape_off[2] = oz;
    n->size[0] = sx;
    n->size[1] = sy;
    n->size[2] = sz;
    n->color[0] = r;
    n->color[1] = g;
    n->color[2] = b;
    n->material = material;
    n->light = light;
    for(int i=0;i<3;i++) {
        n->rot[i].enabled = 0;
    }
}

void set_dof(int id,int axis,float min
            ,float max,float init) {
    DOF  *d = &parts[id].rot[axis];

    d->enabled = 1;
    d->min = min;
    d->max = max;
    d->cur = init;
}

void set_angle(int id,int axis,float deg) {
    DOF  *d = &parts[id].rot[axis];

    if(!d->enabled) {
        return;
    }
    if(deg<d->min) {
        deg = d->min;
    }
    if(deg>d->max) {
        deg = d->max;
    }
    d->cur = deg;
}
void setup_material(Node *n) {
    float material[] = {
        n->color[0],
        n->color[1],
        n->color[2],
        1.0f
    };

    float metal_specular[] = {0.9f, 0.9f, 0.9f, 1.0f};
    float plastic_specular[] = {0.4f, 0.4f, 0.4f, 1.0f};
    float no_specular[] = {0.0f, 0.0f, 0.0f, 1.0f};
    float black[] = {0.0f, 0.0f, 0.0f, 1.0f};

    glMaterialfv(GL_FRONT, GL_EMISSION, black);
    switch(n->material) {
        case MAT_METAL:
            glMaterialfv(GL_FRONT, GL_AMBIENT_AND_DIFFUSE, material);
            glMaterialfv(GL_FRONT, GL_SPECULAR, metal_specular);
            glMaterialf(GL_FRONT, GL_SHININESS, 32.0f);
            break;

        case MAT_PLASTIC:
            glMaterialfv(GL_FRONT, GL_AMBIENT_AND_DIFFUSE, material);
            glMaterialfv(GL_FRONT, GL_SPECULAR, plastic_specular);
            glMaterialf(GL_FRONT, GL_SHININESS, 32.0f);
            break;

        case MAT_DIFFUSE:
            glMaterialfv(GL_FRONT, GL_AMBIENT_AND_DIFFUSE, material);
            glMaterialfv(GL_FRONT, GL_SPECULAR, no_specular);
            glMaterialf(GL_FRONT, GL_SHININESS, 0.0f);
            break;
        case MAT_EMISSION:
            if(n->light)
                n->light->get_color(material);
            glMaterialfv(GL_FRONT, GL_AMBIENT_AND_DIFFUSE, black);
            glMaterialfv(GL_FRONT, GL_SPECULAR, black);
            glMaterialfv(GL_FRONT, GL_EMISSION, material);
            break;
    }
}
void build_things() {
        /*        id          name          joint_pos     shape           shape_off    size         color             material */

    make_node(WORLD,      "world",      0,0,0,        SHAPE_NONE,     0,0,0,       0,0,0,       0,0,0);
    make_node(FLOOR,      "floor",      25,0,25,      SHAPE_BOX,      0,-0.05,0,   50,0.1,50,   0.28,0.3,0.33,    MAT_DIFFUSE);
    make_node(AXES,       "axes",       0,0,0,        SHAPE_SPHERE,   0,0,0,       1.0,0,0,     0.9,0.9,0.9,      MAT_PLASTIC);
    make_node(AXIS_X,     "axis_x",     0,0,0,        SHAPE_CYLINDER, 0,3.0,0,     0.3,6.0,0,   0.95,0.95,0.0,    MAT_PLASTIC);
    make_node(AXIS_Y,     "axis_y",     0,0,0,        SHAPE_CYLINDER, 0,3.0,0,     0.3,6.0,0,   0.95,0.0,0.95,    MAT_PLASTIC);
    make_node(AXIS_Z,     "axis_z",     0,0,0,        SHAPE_CYLINDER, 0,3.0,0,     0.3,6.0,0,   0.0,0.95,0.95,    MAT_PLASTIC);
    parts[AXIS_X].rot[2].cur = -90.0;
    parts[AXIS_Z].rot[0].cur = 90.0;

    /* Obstacles */
    make_node(OBS_0,      "obs_box",    12,0,12,      SHAPE_BOX,      0,1.0,0,     4.0,2.0,4.0, 0.9,0.6,0.2,      MAT_PLASTIC);
    make_node(OBS_1,      "obs_box",    36,0,14,      SHAPE_BOX,      0,0.75,0,    6.0,1.5,3.0, 0.2,0.8,0.8,      MAT_PLASTIC);
    make_node(OBS_2,      "obs_box",    14,0,38,      SHAPE_BOX,      0,2.0,0,     3.0,4.0,3.0, 0.8,0.2,0.7,      MAT_PLASTIC);
    make_node(OBS_3,      "obs_box",    38,0,38,      SHAPE_BOX,      0,1.25,0,    5.0,2.5,5.0, 0.7,0.8,0.2,      MAT_PLASTIC);
    make_node(OBS_4,      "obs_sphere", 25,0,10,      SHAPE_SPHERE,   0,1.5,0,     1.5,0,0,     0.9,0.3,0.2,      MAT_DIFFUSE);
    make_node(OBS_5,      "obs_cylind", 10,0,25,      SHAPE_CYLINDER, 0,1.0,0,     1.5,2.0,0,   0.3,0.9,0.3,      MAT_METAL);
    make_node(OBS_6,      "obs_cylind", 40,0,25,      SHAPE_CYLINDER, 0,3.0,0,     1.0,6.0,0,   0.6,0.4,0.9,      MAT_METAL);
    make_node(OBS_7,      "obs_sphere", 25,0,42,      SHAPE_SPHERE,   0,2.0,0,     2.0,0,0,     0.2,0.6,0.9,      MAT_DIFFUSE);

    make_node(BALL,       "ball",       30,Ball_R,30, SHAPE_SPHERE,   0,0,0,       Ball_R,0,0,  1.0,0.9,0.0,      MAT_PLASTIC);
    make_node(ROBOT,      "robot",      25,0,25,      SHAPE_NONE,     0,0,0,       0,0,0,       0,0,0);

    /* Robot body */
    make_node(PELVIS,     "pelvis",     0,4.4,0,      SHAPE_NONE,     0,0,0,       0,0,0,       0,0,0);
    make_node(TORSO,      "torso",      0,0,0,        SHAPE_BOX,      0,1.5,0,     2.3,2.9,1.1, 1.0,0.85,0.75,    MAT_METAL);
    make_node(NECK,       "neck",       0,3.0,0,      SHAPE_CYLINDER, 0,0.1,0,     0.3,0.2,0,   1.0,0.85,0.75,    MAT_METAL);
    make_node(HEAD,       "head",       0,0.2,0,      SHAPE_BOX,      0,0.6,0,     1.2,1.2,1.2, 1.0,0.85,0.75,    MAT_METAL);

    /* Left arm */
    make_node(L_SHOULDER, "l_upperarm", 1.5,2.8,0,    SHAPE_BOX,      0,-0.9,0,    0.5,1.7,0.5, 1.0,0.85,0.75,    MAT_METAL);
    make_node(L_ELBOW,    "l_forearm",  0,-1.8,0,     SHAPE_BOX,      0,-0.8,0,    0.4,1.5,0.4, 1.0,0.85,0.75,    MAT_METAL);
    make_node(L_HAND,     "l_hand",     0,-1.6,0,     SHAPE_SPHERE,   0,-0.3,0,    0.35,0,0,    1.0,0.85,0.75,    MAT_METAL);

    /* Right arm */
    make_node(R_SHOULDER, "r_upperarm", -1.5,2.8,0,   SHAPE_BOX,      0,-0.9,0,    0.5,1.7,0.5, 1.0,0.85,0.75,    MAT_METAL);
    make_node(R_ELBOW,    "r_forearm",  0,-1.8,0,     SHAPE_BOX,      0,-0.8,0,    0.4,1.5,0.4, 1.0,0.85,0.75,    MAT_METAL);
    make_node(R_HAND,     "r_hand",     0,-1.6,0,     SHAPE_SPHERE,   0,-0.3,0,    0.35,0,0,    1.0,0.85,0.75,    MAT_METAL);

    /* Left leg */
    make_node(L_HIP,      "l_thigh",    0.6,0,0,      SHAPE_BOX,      0,-1.0,0,    0.8,2.0,0.8, 1.0,0.85,0.75,    MAT_METAL);
    make_node(L_KNEE,     "l_shin",     0,-2.0,0,     SHAPE_BOX,      0,-1.0,0,    0.65,2.0,0.65,1.0,0.85,0.75,   MAT_METAL);
    make_node(L_FOOT,     "l_foot",     0,-2.0,0,     SHAPE_BOX,      0,-0.2,0.25, 0.75,0.35,1.25,1.0,0.85,0.75,  MAT_METAL);

    /* Right leg */
    make_node(R_HIP,      "r_thigh",    -0.6,0,0,     SHAPE_BOX,      0,-1.0,0,    0.8,2.0,0.8, 1.0,0.85,0.75,    MAT_METAL);
    make_node(R_KNEE,     "r_shin",     0,-2.0,0,     SHAPE_BOX,      0,-1.0,0,    0.65,2.0,0.65,1.0,0.85,0.75,   MAT_METAL);
    make_node(R_FOOT,     "r_foot",     0,-2.0,0,     SHAPE_BOX,      0,-0.2,0.25, 0.75,0.35,1.25,1.0,0.85,0.75,  MAT_METAL);

    /* Clothes */
    make_node(C_BLAZER,   "blazer",     0,0,0,        SHAPE_BOX,      0,1.5,0,     2.4,3.0,1.2, 0.52,0.46,0.43,   MAT_METAL);
    make_node(C_SHIRT,    "shirt",      0,0,0,        SHAPE_BOX,      0,2.4,0.61,  0.6,1.2,0.06,0.95,0.95,0.97,   MAT_DIFFUSE);
    make_node(C_RIBBON,   "ribbon",     0,0,0,        SHAPE_BOX,      0,2.75,0.66, 0.35,0.25,0.06,0.8,0.1,0.15,   MAT_DIFFUSE);
    make_node(C_SKIRT,    "skirt",      0,0,0,        SHAPE_BOX,      0,-0.5,0,    2.6,1.4,1.5, 0.25,0.35,0.62,   MAT_DIFFUSE);
    make_node(C_COLLAR,   "collar",     0,0,0,        SHAPE_BOX,      0,0.1,0,     0.65,0.2,0.65,0.95,0.95,0.97,  MAT_DIFFUSE);

    /* Hair */
    make_node(C_HAIR,     "hair",       0,0,0,        SHAPE_BOX,      0,1.0,-0.05, 1.3,0.6,1.35,0.35,0.2,0.45,    MAT_DIFFUSE);
    make_node(C_HAIR_BACK,"hair_back",  0,0,0,        SHAPE_BOX,      0,0.55,-0.4, 1.3,1.1,0.5, 0.35,0.2,0.45,    MAT_DIFFUSE);
    make_node(C_HAIR_LONG,"hair_long",  0,0,0,        SHAPE_BOX,      0,1.65,-0.8, 1.4,3.1,0.4, 0.35,0.2,0.45,    MAT_DIFFUSE);

    /* Sleeves */
    make_node(C_L_SLEEVE, "l_sleeve",   0,0,0,        SHAPE_BOX,      0,-0.9,0,    0.6,1.8,0.6, 0.52,0.46,0.43,   MAT_METAL);
    make_node(C_L_CUFF,   "l_cuff",     0,0,0,        SHAPE_BOX,      0,-0.8,0,    0.5,1.6,0.5, 0.52,0.46,0.43,   MAT_METAL);
    make_node(C_R_SLEEVE, "r_sleeve",   0,0,0,        SHAPE_BOX,      0,-0.9,0,    0.6,1.8,0.6, 0.52,0.46,0.43,   MAT_METAL);
    make_node(C_R_CUFF,   "r_cuff",     0,0,0,        SHAPE_BOX,      0,-0.8,0,    0.5,1.6,0.5, 0.52,0.46,0.43,   MAT_METAL);

    /* Socks and shoes */
    make_node(C_L_SOCK,   "l_sock",     0,0,0,        SHAPE_BOX,      0,-1.6,0,    0.7,0.8,0.7, 0.95,0.95,0.97,   MAT_DIFFUSE);
    make_node(C_L_SHOE,   "l_shoe",     0,0,0,        SHAPE_BOX,      0,-0.2,0.25, 0.8,0.4,1.3, 0.3,0.2,0.15,     MAT_PLASTIC);
    make_node(C_R_SOCK,   "r_sock",     0,0,0,        SHAPE_BOX,      0,-1.6,0,    0.7,0.8,0.7, 0.95,0.95,0.97,   MAT_DIFFUSE);
    make_node(C_R_SHOE,   "r_shoe",     0,0,0,        SHAPE_BOX,      0,-0.2,0.25, 0.8,0.4,1.3, 0.3,0.2,0.15,     MAT_PLASTIC);
    /* Lights */

    make_node(SUN, "sun",
          0,0,0,
          SHAPE_SPHERE,
          0,0,0,
          2.0,0,0,
          1.0,1.0,1.0,
          MAT_EMISSION, &sun);

make_node(POINT_LIGHT, "point_light",
          25,12,45,
          SHAPE_SPHERE,
          0,0,0,
          0.5,0,0,
          1.0,1.0,1.0,
          MAT_EMISSION, &point_light);

make_node(HEAD_LIGHT, "head_light",
          0,0.45,0.7,
          SHAPE_SPHERE,
          0,0,0,
          0.15,0,0,
          1.0,1.0,0.8,
          MAT_EMISSION, &head_light);
    for(int i=FLOOR;i<=ROBOT;i++) {
        parts[WORLD].child.push_back(&parts[i]);
    }
    parts[WORLD].child.push_back(&parts[SUN]);
    parts[WORLD].child.push_back(&parts[POINT_LIGHT]);
    parts[AXES].child.push_back(&parts[AXIS_X]);
    parts[AXES].child.push_back(&parts[AXIS_Y]);
    parts[AXES].child.push_back(&parts[AXIS_Z]);
    parts[ROBOT].child.push_back(&parts[PELVIS]);
    parts[PELVIS].child.push_back(&parts[TORSO]);
    parts[TORSO].child.push_back(&parts[NECK]);
    parts[NECK].child.push_back(&parts[HEAD]);
    parts[TORSO].child.push_back(&parts[L_SHOULDER]);
    parts[L_SHOULDER].child.push_back(&parts[L_ELBOW]);
    parts[L_ELBOW].child.push_back(&parts[L_HAND]);
    parts[TORSO].child.push_back(&parts[R_SHOULDER]);
    parts[R_SHOULDER].child.push_back(&parts[R_ELBOW]);
    parts[R_ELBOW].child.push_back(&parts[R_HAND]);
    parts[PELVIS].child.push_back(&parts[L_HIP]);
    parts[L_HIP].child.push_back(&parts[L_KNEE]);
    parts[L_KNEE].child.push_back(&parts[L_FOOT]);
    parts[PELVIS].child.push_back(&parts[R_HIP]);
    parts[R_HIP].child.push_back(&parts[R_KNEE]);
    parts[R_KNEE].child.push_back(&parts[R_FOOT]);

    parts[TORSO].child.push_back(&parts[C_BLAZER]);
    parts[TORSO].child.push_back(&parts[C_SHIRT]);
    parts[TORSO].child.push_back(&parts[C_RIBBON]);
    parts[PELVIS].child.push_back(&parts[C_SKIRT]);
    parts[NECK].child.push_back(&parts[C_COLLAR]);
    parts[HEAD].child.push_back(&parts[C_HAIR]);
    parts[HEAD].child.push_back(&parts[C_HAIR_BACK]);
    parts[HEAD].child.push_back(&parts[HEAD_LIGHT]);
    parts[TORSO].child.push_back(&parts[C_HAIR_LONG]);
    parts[L_SHOULDER].child.push_back(&parts[C_L_SLEEVE]);
    parts[L_ELBOW].child.push_back(&parts[C_L_CUFF]);
    parts[R_SHOULDER].child.push_back(&parts[C_R_SLEEVE]);
    parts[R_ELBOW].child.push_back(&parts[C_R_CUFF]);
    parts[L_KNEE].child.push_back(&parts[C_L_SOCK]);
    parts[L_FOOT].child.push_back(&parts[C_L_SHOE]);
    parts[R_KNEE].child.push_back(&parts[C_R_SOCK]);
    parts[R_FOOT].child.push_back(&parts[C_R_SHOE]);

    set_dof(TORSO,     1, -90.0, 90.0,0.0);
    set_dof(TORSO,     0, -10.0, 60.0,0.0);
    set_dof(NECK,      1, -80.0, 80.0,0.0);
    set_dof(NECK,      0, -30.0, 40.0,0.0);
    set_dof(L_SHOULDER,0,-180.0, 60.0,0.0);
    set_dof(L_SHOULDER,2,   0.0,120.0,0.0);
    set_dof(L_ELBOW,   0,-140.0,  0.0,0.0);
    set_dof(L_HAND,    0, -60.0, 60.0,0.0);
    set_dof(R_SHOULDER,0,-180.0, 60.0,0.0);
    set_dof(R_SHOULDER,2,-120.0,  0.0,0.0);
    set_dof(R_ELBOW,   0,-140.0,  0.0,0.0);
    set_dof(R_HAND,    0, -60.0, 60.0,0.0);
    set_dof(L_HIP,     0,-100.0, 45.0,0.0);
    set_dof(L_HIP,     2,   0.0, 45.0,0.0);
    set_dof(L_KNEE,    0,   0.0,140.0,0.0);
    set_dof(L_FOOT,    0, -60.0, 60.0,0.0);
    set_dof(R_HIP,     0,-100.0, 45.0,0.0);
    set_dof(R_HIP,     2, -45.0,  0.0,0.0);
    set_dof(R_KNEE,    0,   0.0,140.0,0.0);
    set_dof(R_FOOT,    0, -60.0, 60.0,0.0);
}
void transform_node(Node *n) {
    glTranslatef(n->joint_pos[0],n->joint_pos[1],n->joint_pos[2]);
    glRotatef(n->rot[1].cur,0.0,1.0,0.0);
    glRotatef(n->rot[0].cur,1.0,0.0,0.0);
    glRotatef(n->rot[2].cur,0.0,0.0,1.0);
}
void setup_light(Light *light) {
    GLenum id = light->id;
    if(!light->enabled) {
        glDisable(id);
        return;
    }
    glEnable(id);

    float ambient[4]  = {0,0,0,1};
    float diffuse[4]  = {0,0,0,1};
    float specular[4] = {0,0,0,1};

    light->get_color(diffuse);

    for(int i=0;i<3;i++) {
        ambient[i] = light->ambient[i] * light->intensity;
        specular[i] = light->specular[i] * light->intensity;
    }

    glLightfv(id, GL_AMBIENT, ambient);
    glLightfv(id, GL_DIFFUSE, diffuse);
    glLightfv(id, GL_SPECULAR, specular);

    float pos[4] = {0,0,0,1};

    glLightf(id, GL_SPOT_CUTOFF, 180.0f);

    switch(light->type) {
        case LIGHT_DIRECTIONAL:
            pos[0] = -light->direction[0];
            pos[1] = -light->direction[1];
            pos[2] = -light->direction[2];
            pos[3] = 0.0f;
            glLightfv(id, GL_POSITION, pos);
            break;
        case LIGHT_POINT:
            glLightfv(id, GL_POSITION, pos);
            break;
        case LIGHT_SPOT:
            glLightfv(id, GL_POSITION, pos);
            glLightfv(id, GL_SPOT_DIRECTION, light->direction);
            glLightf(id, GL_SPOT_CUTOFF, light->cutoff);
            glLightf(id, GL_SPOT_EXPONENT, light->exponent);
            break;
    }

    glLightf(id, GL_CONSTANT_ATTENUATION, light->constant);
    glLightf(id, GL_LINEAR_ATTENUATION, light->linear);
    glLightf(id, GL_QUADRATIC_ATTENUATION, light->quadratic);
}
void setup_lights(Node *n) {
    glPushMatrix();

    transform_node(n);

    if(n->light != nullptr) {
        setup_light(n->light);
    }

    for(Node *child : n->child) {
        setup_lights(child);
    }

    glPopMatrix();
}
void init_lights() {
    sun.id = GL_LIGHT1;
    sun.type = LIGHT_DIRECTIONAL;
    sun.intensity = 0.9f;

    point_light.id = GL_LIGHT0;
    point_light.type = LIGHT_POINT;
    point_light.intensity = 0.5f;

    head_light.id = GL_LIGHT2;
    head_light.type = LIGHT_SPOT;

    head_light.direction[0] = 0.0f;
    head_light.direction[1] = -1.0f;
    head_light.direction[2] = 1.0f;

    head_light.diffuse[0] = 1.0f;
    head_light.diffuse[1] = 1.0f;
    head_light.diffuse[2] = 0.8f;

    head_light.intensity = 3.0f;
    head_light.cutoff = 20.0f;
    head_light.exponent = 12.0f;
}
void  myinit() {
    glClearColor(0.0,0.0,0.0,1.0);
    glClear(GL_COLOR_BUFFER_BIT| GL_DEPTH_BUFFER_BIT);

    glEnable(GL_DEPTH_TEST);
    if(sphere==NULL) {
        sphere = gluNewQuadric();
        gluQuadricDrawStyle(sphere,GLU_FILL);
        gluQuadricNormals(sphere,GLU_SMOOTH);
    }
    if(cylind==NULL) {
        cylind = gluNewQuadric();
        gluQuadricDrawStyle(cylind,GLU_FILL);
        gluQuadricNormals(cylind,GLU_SMOOTH);
    }
    glEnable(GL_LIGHTING);
    glEnable(GL_NORMALIZE);
	glShadeModel(GL_SMOOTH);
    glLightModeli(GL_LIGHT_MODEL_LOCAL_VIEWER, GL_TRUE);
    glLightModelfv(GL_LIGHT_MODEL_AMBIENT, global_ambient);
}
void draw_face(const float *a, const float *b,
               const float *d, int count) {
    for(int i=0;i<count;i++) {
        glBegin(GL_QUAD_STRIP);
        for(int j=0;j<=count;j++) {
            for(int k=0;k<2;k++) {
                float p[3];
                float u = float(i+k)/count;
                float v = float(j)/count;

                for(int t=0;t<3;t++) {
                    p[t] = a[t]
                         + u*(b[t]-a[t])
                         + v*(d[t]-a[t]);
                }
                glVertex3fv(p);
            }
        }

        glEnd();
    }
}
void draw_shape(Node *n) {
    static const float  points[][3] = {{-0.5,-0.5,-0.5},{0.5 ,-0.5,-0.5},
                                       {0.5 ,0.5 ,-0.5},{-0.5,0.5 ,-0.5},
                                       {-0.5,-0.5,0.5 },{0.5 ,-0.5,0.5 },
                                       {0.5 ,0.5 ,0.5 },{-0.5,0.5 ,0.5 }};
    static const int    face[][4] = {{0,3,2,1},{0,1,5,4},{1,2,6,5},
                                     {4,5,6,7},{2,3,7,6},{0,4,7,3}};
    static const float  shade[6] = {0.6,0.8,0.7,1.0,0.9,0.7};
    setup_material(n);
    glPushMatrix();
    glTranslatef(n->shape_off[0],n->shape_off[1],
                 n->shape_off[2]);
    if(n->shape==SHAPE_BOX) {
        glScalef(n->size[0],n->size[1],n->size[2]);
        for(int i=0;i<6;i++) {
            glNormal3fv(normals[i]);

            int count = (n==&parts[FLOOR] && i==4) ? 150 : 8;

            draw_face(points[face[i][0]], points[face[i][1]], points[face[i][3]], count);
        }
    } else if(n->shape==SHAPE_SPHERE) {
        glColor3fv(n->color);
        gluSphere(sphere,n->size[0],16,16);
    } else if(n->shape==SHAPE_CYLINDER) {
        glColor3fv(n->color);
        glTranslatef(0.0,n->size[1]/2.0,0.0);
        glRotatef(90.0,1.0,0.0,0.0);
        gluCylinder(cylind,n->size[0],n->size[0],
                    n->size[1],16,2);
        gluDisk(cylind,0.0,n->size[0],16,1);
        glTranslatef(0.0,0.0,n->size[1]);
        gluDisk(cylind,0.0,n->size[0],16,1);
    }
    glPopMatrix();
}

void draw_node(Node *n) {
    glPushMatrix();
    transform_node(n);
    draw_shape(n);

    for(int i=0;i<(int)n->child.size();i++) {
        draw_node(n->child[i]);
    }
    glPopMatrix();
}

void get_extent(Node *o,float *hx,float *hz,float *bottom,float *top) {
    float  hy = o->size[1]/2.0;

    *hx = o->size[0];
    *hz = o->size[0];
    if(o->shape==SHAPE_BOX) {
        *hx = o->size[0]/2.0;
        *hz = o->size[2]/2.0;
    } else if(o->shape==SHAPE_SPHERE) {
        hy = o->size[0];
    }
    *bottom = o->shape_off[1]-hy;
    *top = o->shape_off[1]+hy;
}

float ground_height(float x,float z,float r) {
    float  h=0.0,hx,hz,bottom,top;

    for(int i=OBS_0;i<=BALL;i++) {
        Node  *o = &parts[i];
        if(i==held) {
            continue;
        }
        get_extent(o,&hx,&hz,&bottom,&top);
        top += o->joint_pos[1];
        if(fabs(x-o->joint_pos[0])<hx+r &&
           fabs(z-o->joint_pos[2])<hz+r &&
           top>h) {
            h = top;
        }
    }
    return h;
}

void update_pose() {
    float  s = sin(walk_phase),c = cos(walk_phase);
    float  l_knee = c<0.0 ? -c : 0.0;
    float  r_knee = c>0.0 ? c : 0.0;
    float  r = run_amp<0.5 ? 0.0 : (run_amp-0.5)*2.0;
    float  w = walk_amp*(1.0-r),ra = walk_amp*r;
    float  bend = 55.0*crouch_amp;

    if(walk_amp==0.0 && jump_amp==0.0 && crouch_amp==0.0) {
        if(!posing) {
            return;    
        }
        posing = 0;
    } else {
        posing = 1;
    }

    parts[PELVIS].joint_pos[1] = 0.4+4.0*cos(bend*PI/180.0);
    set_angle(TORSO,0,20.0*run_amp+20.0*crouch_amp);

    set_angle(L_HIP,0,w*30.0*s+ra*(-30.0+50.0*s)
            -jump_amp*40.0-bend);
    set_angle(R_HIP,0,-w*30.0*s+ra*(-30.0-50.0*s)
            -jump_amp*40.0-bend);
    set_angle(L_KNEE,0,w*45.0*l_knee
            +ra*(30.0+35.0*(1.0-s))+jump_amp*70.0+2.0*bend);
    set_angle(R_KNEE,0,w*45.0*r_knee
            +ra*(30.0+35.0*(1.0+s))+jump_amp*70.0+2.0*bend);
    set_angle(L_FOOT,0,-bend);
    set_angle(R_FOOT,0,-bend);

    set_angle(L_SHOULDER,0,-(w*25.0+ra*60.0)*s
            -jump_amp*30.0-crouch_amp*40.0);
    set_angle(L_ELBOW,0,-w*20.0-ra*90.0);
    if(held<0) {
        set_angle(R_SHOULDER,0,(w*25.0+ra*60.0)*s
                -jump_amp*30.0-crouch_amp*40.0);
        set_angle(R_ELBOW,0,-w*20.0-ra*90.0);
    }
}


void approach(float *amp,float target,float rate) {
    if(*amp<target) {
        *amp += rate;
        if(*amp>target) {
            *amp = target;
        }
    } else {
        *amp -= rate;
        if(*amp<target) {
            *amp = target;
        }
    }
}


void walk_step() {
    float  step = Step*(1.0+1.5*run_amp);
    float  x = position[0]+walk_dir*step*sin(self_ang*PI/180.0);
    float  z = position[2]+walk_dir*step*cos(self_ang*PI/180.0);

    if(x<Body_R || x>Floor_Size-Body_R || z<Body_R || z>Floor_Size-Body_R) {
        return;
    }
    if(ground_height(x,z,Body_R)>position[1]+0.01) {
        return;
    }
    position[0] = x;
    position[2] = z;
}


void my_timer(int value) {
    float  ground;

    if(walk_cnt>0) {
        walk_cnt--;
        walk_step();
        walk_phase += walk_dir*(0.18+0.12*run_amp);
    }
    approach(&walk_amp,walk_cnt>0 ? 1.0 : 0.0,0.1);
    approach(&run_amp,walk_cnt>0 && running ? 1.0 : 0.0,0.05);
    approach(&crouch_amp,crouching ? 1.0 : 0.0,0.08);

    ground = ground_height(position[0],position[2],Body_R);
    position[1] += fall_speed;
    fall_speed -= Gravity;
    if(position[1]<=ground) {
        position[1] = ground;
        fall_speed = 0.0;
    }
    approach(&jump_amp,position[1]>ground+0.01 ? 1.0 : 0.0,0.08);
    if(sun_auto) {
        sun_angle += 0.1f;

        if(sun_angle >= 360)
            sun_angle -= 360;
    }
    update_pose();
    glutPostRedisplay();
    glutTimerFunc(16,my_timer,0);
}

void grab_or_drop() {
    float  dx,dz,d,best=3.0,hx,hz,bottom,top;
    std::vector<Node*>  &hand = parts[R_HAND].child,&world = parts[WORLD].child;
    Node  *o;

    if(held>=0) {
        o = &parts[held];
        get_extent(o,&hx,&hz,&bottom,&top);
        d = (Body_R+(hx>hz ? hx : hz))*1.5;
        hand.erase(std::find(hand.begin(),hand.end(),o));
        world.push_back(o);
        o->joint_pos[0] = position[0]+d*sin(self_ang*PI/180.0);
        o->joint_pos[2] = position[2]+d*cos(self_ang*PI/180.0);
        o->joint_pos[1] = ground_height(o->joint_pos[0],o->joint_pos[2],
                                        hx>hz ? hx : hz)-bottom;
        held = -1;
        set_angle(R_SHOULDER,0,0.0);
        set_angle(R_ELBOW,0,0.0);
    } else {
        for(int i=OBS_0;i<=BALL;i++) {
            o = &parts[i];
            get_extent(o,&hx,&hz,&bottom,&top);
            dx = o->joint_pos[0]-position[0];
            dz = o->joint_pos[2]-position[2];
            d = sqrt(dx*dx+dz*dz)-(hx>hz ? hx : hz);
            if(d<best && fabs(o->joint_pos[1]+bottom-position[1])<5.0) {
                best = d;
                held = i;
            }
        }
        if(held>=0) {
            o = &parts[held];
            get_extent(o,&hx,&hz,&bottom,&top);
            world.erase(std::find(world.begin(),world.end(),o));
            hand.push_back(o);
            o->joint_pos[0] = 0.0;
            o->joint_pos[1] = -0.3-parts[R_HAND].size[0]-top;
            o->joint_pos[2] = 0.0;
            set_angle(R_SHOULDER,0,-70.0);
            set_angle(R_ELBOW,0,-20.0);
        }
    }
}

void make_view(int x)
{
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    switch(x){
    case 4:       /* Perspective */

        /* In this sample program, eye position and Xe, Ye, Ze are computed
        by ourselves. Therefore, use them directly; no trabsform is
        applied upon eye coordinate system
        */
        gluLookAt(eye[0], eye[1], eye[2], 
            eye[0]-u[2][0], eye[1]-u[2][1], eye[2]-u[2][2],
            u[1][0], u[1][1], u[1][2]);
        break;

    case 1:       /* X direction parallel viewing */
        gluLookAt(center[0]+60, center[1], center[2],
                center[0], center[1], center[2], 0.0, 1.0, 0.0);
        break;
    case 2:       /* Y direction parallel viewing */
        gluLookAt(center[0], center[1]+60, center[2],
                center[0], center[1], center[2], 1.0, 0.0, 0.0);
        break;
    case 3:
        gluLookAt(center[0], center[1], center[2]+60,
                center[0], center[1], center[2], 0.0, 1.0, 0.0);
        break;
    }
}

void make_projection(int x)
{
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    if(x==4){
        gluPerspective(fovy, (double) width/ (double) height, 1.5, 50.0);
    }else{
        if(width>height)
        glOrtho(-ortho_r, ortho_r, -ortho_r*(float)height/(float)width, 
            ortho_r*(float)height/(float)width, 
            -0.0, 100.0);
        else
        glOrtho(-ortho_r*(float)width/(float)height, 
            ortho_r*(float)width/(float)height, -ortho_r, ortho_r, 
            -0.0, 100.0);
    }
    glMatrixMode(GL_MODELVIEW);
}
void draw_frut() {
    glColor3f(1.0, 1.0, 1.0);

    glBegin(GL_LINE_LOOP);        /* near plane */
        glVertex3f(-1.5*tan(fovy*PI/360)*width/height, -1.5*tan(fovy*PI/360), -1.5);
        glVertex3f( 1.5*tan(fovy*PI/360)*width/height, -1.5*tan(fovy*PI/360), -1.5);
        glVertex3f( 1.5*tan(fovy*PI/360)*width/height,  1.5*tan(fovy*PI/360), -1.5);
        glVertex3f(-1.5*tan(fovy*PI/360)*width/height,  1.5*tan(fovy*PI/360), -1.5);
    glEnd();

    glBegin(GL_LINE_LOOP);        /* far plane */
        glVertex3f(-50.0*tan(fovy*PI/360)*width/height, -50.0*tan(fovy*PI/360), -50.0);
        glVertex3f( 50.0*tan(fovy*PI/360)*width/height, -50.0*tan(fovy*PI/360), -50.0);
        glVertex3f( 50.0*tan(fovy*PI/360)*width/height,  50.0*tan(fovy*PI/360), -50.0);
        glVertex3f(-50.0*tan(fovy*PI/360)*width/height,  50.0*tan(fovy*PI/360), -50.0);
    glEnd();

    glBegin(GL_LINES);            /* 4 edges from eye */
        glVertex3f(0, 0, 0);
        glVertex3f(-50.0*tan(fovy*PI/360)*width/height, -50.0*tan(fovy*PI/360), -50.0);
        glVertex3f(0, 0, 0);
        glVertex3f( 50.0*tan(fovy*PI/360)*width/height, -50.0*tan(fovy*PI/360), -50.0);
        glVertex3f(0, 0, 0);
        glVertex3f( 50.0*tan(fovy*PI/360)*width/height,  50.0*tan(fovy*PI/360), -50.0);
        glVertex3f(0, 0, 0);
        glVertex3f(-50.0*tan(fovy*PI/360)*width/height,  50.0*tan(fovy*PI/360), -50.0);
    glEnd();
}
void draw_view()
{
    glMatrixMode(GL_MODELVIEW);

    /*----Draw eye coord. axes -----*/
    float m[16] = {
        u[0][0], u[0][1], u[0][2], 0.0,   /* Xe */
        u[1][0], u[1][1], u[1][2], 0.0,   /* Ye */
        u[2][0], u[2][1], u[2][2], 0.0,   /* Ze */
        eye[0],  eye[1],  eye[2],  1.0 }; /* origin */

    glPushMatrix();
    glMultMatrixf(m);
    draw_frut();
        glScalef(0.6, 0.6, 0.6);
    draw_node(&parts[AXES]);
    glPopMatrix();
}
void draw_viewport(int x, int vx, int vy, int vw, int vh)
{
    glViewport(vx, vy, vw, vh);
    make_view(x);
    make_projection(x);
    setup_lights(&parts[WORLD]);
    draw_node(&parts[WORLD]);
    if(x!=4){
        make_view(x);
        draw_view();
    }
}
void update_sun() {
    float rad = sun_angle * PI / 180.0;
    float x = cos(rad);
    float y = sin(rad);

    parts[SUN].joint_pos[0] = 25 + sun_radius * x;
    parts[SUN].joint_pos[1] = sun_radius * y;
    parts[SUN].joint_pos[2] = 25;
    sun.direction[0] = -x;
    sun.direction[1] = -y;
    sun.direction[2] = 0;
    float h = std::max(0.0f, y);

    if(sun.color_index == 0) {
        sun.diffuse[0] = 1.0f;
        sun.diffuse[1] = 0.3f + 0.7f*h;
        sun.diffuse[2] = 0.1f + 0.9f*h;
    }

    sun.intensity = sun_power * h;

    for(int i=0;i<3;i++) {
        sun.specular[i] = sun.diffuse[i];
    }

    parts[SUN].shape = (y >= 0) ? SHAPE_SPHERE : SHAPE_NONE;
}
void display() {
    update_sun();
    int w2 = width/2, h2 = height/2;
    glClear(GL_COLOR_BUFFER_BIT| GL_DEPTH_BUFFER_BIT);
    if(style==0){
        draw_viewport(1, 0,  h2, w2, h2);  /* x: top-left */
        draw_viewport(2, w2, h2, w2, h2);  /* y: top-right */
        draw_viewport(3, 0,  0,  w2, h2);  /* z: bottom-left */
        draw_viewport(4, w2, 0,  w2, h2);  /* persp */
    }else{
        draw_viewport(style, 0, 0, width, height);
    }
    glutSwapBuffers();
    return;
}

void my_reshape(int w,int h) {
    if(h==0) h = 1;
    width = w;
    height = h;
    glutPostRedisplay();
}

void cam_move(int k, float d) {
    for(int i=0;i<3;i++) eye[i] += d*u[k][i];
}

void cam_rotate(int a, int b, int dir) {
    float s = -dir*sv, ta, tb;

    for(int i=0;i<3;i++){
        ta = cv*u[a][i] + s*u[b][i];
        tb = -s*u[a][i] + cv*u[b][i];
        u[a][i] = ta;
        u[b][i] = tb;
    }
}

int camera_key(unsigned char key) {
    if(key=='z') {             /* roll */
        cam_rotate(0, 1, 1);
    } else if(key=='Z') {
        cam_rotate(0, 1, -1);
    } else if(key=='x') {      /* pitch */
        cam_rotate(1, 2, 1);
    } else if(key=='X') {
        cam_rotate(1, 2, -1);
    } else if(key=='c') {      /* yaw */
        cam_rotate(0, 2, 1);
    } else if(key=='C') {
        cam_rotate(0, 2, -1);
    } else if(key=='5') {      /* sway */
        cam_move(0, 0.5);
    } else if(key=='%') {
        cam_move(0, -0.5);
    } else if(key=='6') {      /* heave */
        cam_move(1, 0.5);
    } else if(key=='^') {
        cam_move(1, -0.5);
    } else if(key=='7') {      /* surge */
        cam_move(2, 0.5);
    } else if(key=='&') {
        cam_move(2, -0.5);
    } else if(key>='0' && key<='4') {
        style = key - '0';     /* projection method */
    } else if(key=='+') {  /* zoom in */
        fovy -= 5.0;
        if(fovy<10.0) fovy = 10.0;
        ortho_r -= 2.0;
        if(ortho_r<5.0) ortho_r = 5.0;
    } else if(key=='-') {            /* zoom out */
        fovy += 5.0;
        if(fovy>160.0) fovy = 160.0;
        ortho_r += 2.0;
    } else {
        return 0;
    }
    return 1;
}


int light_key(unsigned char key) {
    if(key=='t') {
        sun_angle += 5.0f;
    } else if(key=='T') {
        sun_angle -= 5.0f;
    } else if(key=='y') {
        sun_auto = !sun_auto;
    } else if(key=='p') {
        head_light.enabled = !head_light.enabled;
    } else if(key=='[') {
        point_light.intensity -= 0.1f;
        if(point_light.intensity < 0)
            point_light.intensity = 0;
    } else if(key==']') {
        point_light.intensity += 0.1f;
    } else if(key=='i') {
        point_light.enabled = !point_light.enabled;
    } else if(key=='o') {
        point_light.next_color();
    } else if(key=='h') {
        head_light.direction[0] += 0.1f;
    } else if(key=='H') {
        head_light.direction[0] -= 0.1f;
    } else if(key=='k') {
        head_light.direction[1] += 0.1f;
    } else if(key=='K') {
        head_light.direction[1] -= 0.1f;
    } else if(key=='8') {
        head_light.cutoff =
            std::max(0.0f, head_light.cutoff-2.0f);
    } else if(key=='9') {
        head_light.cutoff =
            std::min(90.0f, head_light.cutoff+2.0f);
    } else if(key=='/') {
        head_light.exponent =
            std::max(0.0f, head_light.exponent-2.0f);
    } else if(key=='?') {
        head_light.exponent =
            std::min(128.0f, head_light.exponent+2.0f);
    } else if(key=='.') {
        head_light.intensity =
            std::max(0.0f, head_light.intensity-0.2f);
    } else if(key=='>') {
        head_light.intensity += 0.2f;
    } else if(key=='I') {
        sun.enabled = !sun.enabled;
    } else if(key=='O') {
        sun.next_color();
    } else if(key=='{') {
        sun_power = std::max(0.0f, sun_power-0.1f);
    } else if(key=='}') {
        sun_power += 0.1f;
    } else {
        return 0;
    }

    if(sun_angle >= 360) sun_angle -= 360;
    if(sun_angle < 0) sun_angle += 360;

    return 1;
}
int robot_key(unsigned char key)
{
    if(key=='w') {             /* walk forward */
        if(!crouching) {
            walk_dir = 1;
            walk_cnt = 40;
            running = 0;
        }
    } else if(key=='s') {      /* walk backward */
        if(!crouching) {
            walk_dir = -1;
            walk_cnt = 40;
            running = 0;
        }
    } else if(key=='r') {      /* run forward */
        if(!crouching) {
            walk_dir = 1;
            walk_cnt = 40;
            running = 1;
        }
    } else if(key=='v') {      /* crouch down / stand up */
        crouching = !crouching;
        if(crouching) {
            walk_cnt = 0;
        }
    } else if(key=='a') {      /* turn left */
        self_ang += 10.0;
    } else if(key=='d') {      /* turn right */
        self_ang -= 10.0;
    } else if(key==' ') {      /* jump, only from the ground */
        if(position[1]<=ground_height(position[0],position[2],Body_R)+0.01) {
            fall_speed = JumpSpeed;
        }
    } else if(key=='e') {      /* pick up or put down the ball */
        grab_or_drop();
    } else if(key=='n') {      /* left hip */
        set_angle(L_HIP,0,parts[L_HIP].rot[0].cur-5.0);
    } else if(key=='N') {
        set_angle(L_HIP,0,parts[L_HIP].rot[0].cur+5.0);
    } else if(key=='m') {      /* right hip */
        set_angle(R_HIP,0,parts[R_HIP].rot[0].cur-5.0);
    } else if(key=='M') {
        set_angle(R_HIP,0,parts[R_HIP].rot[0].cur+5.0);
    } else if(key=='b') {      /* left knee */
        set_angle(L_KNEE,0,parts[L_KNEE].rot[0].cur+5.0);
    } else if(key=='B') {
        set_angle(L_KNEE,0,parts[L_KNEE].rot[0].cur-5.0);
    } else if(key==',') {      /* right knee */
        set_angle(R_KNEE,0,parts[R_KNEE].rot[0].cur+5.0);
    } else if(key=='<') {
        set_angle(R_KNEE,0,parts[R_KNEE].rot[0].cur-5.0);
    } else if(key=='g') {      /* left elbow */
        set_angle(L_ELBOW,0,parts[L_ELBOW].rot[0].cur-5.0);
    } else if(key=='G') {
        set_angle(L_ELBOW,0,parts[L_ELBOW].rot[0].cur+5.0);
    } else if(key=='l') {      /* right elbow */
        set_angle(R_ELBOW,0,parts[R_ELBOW].rot[0].cur-5.0);
    } else if(key=='L') {
        set_angle(R_ELBOW,0,parts[R_ELBOW].rot[0].cur+5.0);
    } else if(key=='f') {      /* left wrist */
        set_angle(L_HAND,0,parts[L_HAND].rot[0].cur-5.0);
    } else if(key=='F') {
        set_angle(L_HAND,0,parts[L_HAND].rot[0].cur+5.0);
    } else if(key==';') {      /* right wrist */
        set_angle(R_HAND,0,parts[R_HAND].rot[0].cur-5.0);
    } else if(key==':') {
        set_angle(R_HAND,0,parts[R_HAND].rot[0].cur+5.0);
    } else if(key=='u') {      /* turn the head */
        set_angle(NECK,1,parts[NECK].rot[1].cur+5.0);
    } else if(key=='U') {
        set_angle(NECK,1,parts[NECK].rot[1].cur-5.0);
    } else if(key=='j') {      /* bend the waist */
        set_angle(TORSO,0,parts[TORSO].rot[0].cur+5.0);
    } else if(key=='J') {
        set_angle(TORSO,0,parts[TORSO].rot[0].cur-5.0);
    } else {
        return 0;
    }
    return 1;
}
void my_quit(unsigned char key,int x,int y) {
    if(key=='Q'||key=='q') {
        exit(0);
    }
    if(!camera_key(key) && !robot_key(key)) {
        light_key(key);
    }
    glutPostRedisplay();
}

int main(int argc,char **argv) {
    init_lights();
    build_things();
    
    glutInit(&argc,argv);

    glutInitDisplayMode(GLUT_DOUBLE| GLUT_RGB| GLUT_DEPTH);

    glutInitWindowSize(width,height);
    glutCreateWindow("robot");

    myinit();

    glutDisplayFunc(display);
    glutReshapeFunc(my_reshape);
    glutKeyboardFunc(my_quit);
    glutTimerFunc(16,my_timer,0);

    glutMainLoop();
    return 0;
}