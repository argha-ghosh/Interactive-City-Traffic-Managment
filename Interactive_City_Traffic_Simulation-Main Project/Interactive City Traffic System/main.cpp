/*
=======================================================================
 PROJECT: INTERACTIVE CITY TRAFFIC SIMULATION
 Course: Computer Graphics (CSC3224)
 University: American International University-Bangladesh

 Language : C++   |  Library : OpenGL + FreeGLUT
 IDE      : Code::Blocks 20.03  |  Compiler : MinGW
 Structure: Single main.cpp file

 GROUP MEMBERS:
 1. Argha Ghosh      - City Environment
                     - Rainy Scenario Simulation              [new scenario]
 2. Ashfaq Khandaker - Vehicle Design and Animation
 3. Esmail Akash     - Traffic Signal System
                     - Rainy Night (plot and buildings)       [new scenario]
 4. Murshed Ahmed    - Simulation Engine and User Interface
                     - Rainy Day (plot and weather)           [new scenario]

 HOW TO CONTROL (keyboard):
   1      -> RED light    (cars stop)
   2      -> YELLOW light (cars slow down)
   3      -> GREEN light  (cars move)
   SPACE  -> Pause / Resume
   D      -> Day mode
   N      -> Night mode
   + / -  -> Increase / decrease simulation speed
   R      -> Reset simulation
   W      -> Rainy scenario on / off (works with day and night)
   UP     -> More rain  (rainy scenario)
   DOWN   -> Less rain  (rainy scenario)
   H      -> Show / hide help screen
   ESC    -> Exit
=======================================================================
*/

#include <GL/freeglut.h>   // FreeGLUT: window, keyboard, timer, text
#include <GL/glu.h>        // GLU: gluOrtho2D (2D projection)
#include <cmath>           // sinf, cosf, sqrtf, fmodf
#include <cstdio>          // sprintf (build text strings)
#include <cstdlib>         // exit()

// =====================================================================
// SHARED VARIABLES (used by all team members' parts)
// =====================================================================

const float PI = 3.14159265f;   // Value of pi, used for circles

// Window size (also used as our drawing coordinate system size)
const int SCREEN_W = 1200;
const int SCREEN_H = 700;

// Total number of cars in the simulation
const int MAX_CARS = 6;

// Road position and size
const float ROAD_Y   = 105.0f;            // Bottom edge of the road
const float ROAD_H   = 165.0f;            // Road height
const float ROAD_TOP = ROAD_Y + ROAD_H;   // Top edge of the road

// Stop line and the place where a car should stop before it
const float STOP_LINE     = 830.0f;                          // X position of the stop line
const float CAR_LENGTH    = 76.0f;                           // Length of one car
const float STOP_POSITION = STOP_LINE - CAR_LENGTH - 10.0f;  // Car front stops 10 px before the line

// Distance of one full loop (used to find the car ahead when cars wrap around)
const float LOOP_DISTANCE = 1450.0f;

// Simulation state
bool  paused    = false;   // true = animation stopped
bool  showHelp  = false;   // true = help screen visible

float simulationSpeed = 1.0f;   // Speed multiplier (0.25x to 4x)
float simulationTime  = 0.0f;   // Total running time (used for clouds and stars)

// dayAmount: 1 = full day, 0 = full night (smoothly changes)
float dayAmount       = 1.0f;
float targetDayAmount = 1.0f;   // Value that dayAmount is moving toward

// Traffic signal state:
// 0 = RED, 1 = GREEN, 2 = YELLOW
int trafficSignal = 0;

// Current rotation angle of wheels (degrees)
float wheelRotation = 0.0f;

// X position of each car
float carPositions[MAX_CARS] = { -150.0f, 60.0f, 220.0f, 380.0f, 540.0f, 700.0f };

// Current speed of each car (all start from 0)
float carSpeeds[MAX_CARS] = { 0, 0, 0, 0, 0, 0 };

// RGB color of each car
float carColors[MAX_CARS][3] =
{
    {0.92f, 0.12f, 0.15f},   // Red
    {0.10f, 0.40f, 0.95f},   // Blue
    {0.98f, 0.68f, 0.08f},   // Yellow
    {0.10f, 0.70f, 0.35f},   // Green
    {0.65f, 0.22f, 0.85f},   // Purple
    {0.90f, 0.90f, 0.94f}    // White
};

// ------------------ RAINY SCENARIO VARIABLES ------------------
bool  rainyMode   = false;   // true = rainy scenario is on
int   rainPercent = 50;      // Rain strength chosen by the user (10 to 100)
float rainAmount  = 0.5f;    // Rain on screen (0 to 1), moves smoothly to rainPercent

const int MAX_RAIN_DROPS  = 700;   // Drops at 100% rain
const int MAX_RAIN_CLOUDS = 20;    // Clouds at 100% rain
const int MAX_RINGS       = 60;    // Water rings on the road at 100% rain

// =====================================================================
// COMMON GRAPHICS FUNCTIONS (small helpers used everywhere)
// =====================================================================

// Keep a value between low and high
float clampValue(float value, float low, float high)
{
    if (value < low)  return low;
    if (value > high) return high;
    return value;
}

// Blend between a and b. amount=0 gives a, amount=1 gives b.
// Used to change colors smoothly between night and day.
float mix(float a, float b, float amount)
{
    return a + (b - a) * amount;
}

// Set drawing color (red, green, blue)
void setColor(float r, float g, float b)
{
    glColor3f(r, g, b);
}

// Set drawing color with transparency (alpha)
void setColorA(float r, float g, float b, float a)
{
    glColor4f(r, g, b, a);
}

// Draw a filled rectangle (x, y = bottom-left corner)
void drawRect(float x, float y, float w, float h)
{
    glBegin(GL_QUADS);
    glVertex2f(x,     y);       // bottom-left
    glVertex2f(x + w, y);       // bottom-right
    glVertex2f(x + w, y + h);   // top-right
    glVertex2f(x,     y + h);   // top-left
    glEnd();
}

// Draw a rectangle with a color gradient (color 1 on top, color 2 at bottom)
void drawGradientRect(float x, float y, float w, float h,
                      float r1, float g1, float b1,
                      float r2, float g2, float b2)
{
    glBegin(GL_QUADS);

    glColor3f(r1, g1, b1);       // Top color
    glVertex2f(x,     y + h);    // top-left
    glVertex2f(x + w, y + h);    // top-right

    glColor3f(r2, g2, b2);       // Bottom color
    glVertex2f(x + w, y);        // bottom-right
    glVertex2f(x,     y);        // bottom-left

    glEnd();
}

// Draw a filled circle using a triangle fan
void drawCircle(float x, float y, float radius, int segments = 40)
{
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(x, y);   // Center point

    // Go around the circle and place points on the edge
    for (int i = 0; i <= segments; i++)
    {
        float angle = 2.0f * PI * i / segments;
        glVertex2f(x + cosf(angle) * radius, y + sinf(angle) * radius);
    }

    glEnd();
}

// Draw a filled ellipse (rx = width radius, ry = height radius)
void drawEllipse(float x, float y, float rx, float ry)
{
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(x, y);   // Center point

    for (int i = 0; i <= 40; i++)
    {
        float angle = 2.0f * PI * i / 40;
        glVertex2f(x + cosf(angle) * rx, y + sinf(angle) * ry);
    }

    glEnd();
}

// Draw a straight line from (x1,y1) to (x2,y2)
void drawLine(float x1, float y1, float x2, float y2)
{
    glBegin(GL_LINES);
    glVertex2f(x1, y1);
    glVertex2f(x2, y2);
    glEnd();
}

// Draw text on the screen at (x, y)
void drawText(float x, float y, const char* text)
{
    glRasterPos2f(x, y);   // Where the text starts

    // Draw one character at a time until the string ends
    for (const char* p = text; *p; p++)
    {
        glutBitmapCharacter(GLUT_BITMAP_8_BY_13, *p);
    }
}

// =====================================================================
// MEMBER 1: ARGHA GHOSH
// CITY ENVIRONMENT AND GRAPHICAL BACKGROUND
// =====================================================================

// ---------------------------------------------------------------------
// SKY, SUN, MOON AND STARS
// ---------------------------------------------------------------------

// Done by: Argha Ghosh
void drawSky()
{
    // Top and bottom sky colors change smoothly between night and day
    float topR = mix(0.025f, 0.16f, dayAmount);
    float topG = mix(0.035f, 0.58f, dayAmount);
    float topB = mix(0.13f,  0.92f, dayAmount);

    float bottomR = mix(0.09f, 0.70f, dayAmount);
    float bottomG = mix(0.12f, 0.86f, dayAmount);
    float bottomB = mix(0.25f, 0.98f, dayAmount);

    // Draw the sky as a gradient rectangle
    drawGradientRect(0, 290, SCREEN_W, 410,
                     topR, topG, topB,
                     bottomR, bottomG, bottomB);

    // Turn on transparency for glow, moon and stars
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // ------------------ SUN (daytime only) ------------------
    if (dayAmount > 0.05f)
    {
        // Outer glow
        setColorA(1.0f, 0.80f, 0.20f, 0.16f * dayAmount);
        drawCircle(1030, 580, 65);

        // Inner glow
        setColorA(1.0f, 0.85f, 0.25f, 0.35f * dayAmount);
        drawCircle(1030, 580, 48);

        // Main sun
        setColorA(1.0f, 0.84f, 0.20f, dayAmount);
        drawCircle(1030, 580, 35);
    }

    // ------------------ MOON (night only) ------------------
    if (dayAmount < 0.95f)
    {
        float moonAlpha = 1.0f - dayAmount;   // Moon appears as the day fades

        // Moon body
        setColorA(0.88f, 0.91f, 1.0f, moonAlpha);
        drawCircle(1030, 580, 31);

        // Moon craters
        setColorA(0.68f, 0.73f, 0.84f, moonAlpha * 0.65f);
        drawCircle(1020, 590, 5);
        drawCircle(1041, 573, 4);
        drawCircle(1025, 568, 3);
    }

    // ------------------ TWINKLING STARS ------------------
    for (int i = 0; i < 70; i++)
    {
        // Fixed star position calculated from the star number
        float x = (i * 173 + 35) % SCREEN_W;
        float y = 310 + ((i * 91) % 350);

        // Brightness goes up and down over time (twinkle)
        float brightness = 0.55f + 0.45f * sinf(simulationTime * 2.0f + i);

        // Stars are visible only at night
        setColorA(1.0f, 1.0f, 1.0f, brightness * (1.0f - dayAmount));
        drawCircle(x, y, 1.5f, 12);
    }

    glDisable(GL_BLEND);   // Turn transparency off again
}

// ---------------------------------------------------------------------
// MOVING CLOUDS
// ---------------------------------------------------------------------

// Draw one cloud made of 3 circles and 1 rectangle
// Done by: Argha Ghosh
void drawCloud(float x, float y)
{
    // Cloud is white in the day and dark blue at night
    setColor(mix(0.10f, 1.0f, dayAmount),
             mix(0.13f, 1.0f, dayAmount),
             mix(0.24f, 1.0f, dayAmount));

    drawCircle(x,      y,      19);
    drawCircle(x + 23, y + 10, 25);
    drawCircle(x + 52, y,      20);
    drawRect(x - 5, y - 17, 62, 18);   // Flat bottom of the cloud
}

// Draw 3 clouds moving left to right
// Done by: Argha Ghosh
void drawClouds()
{
    // Hide clouds in deep night
    if (dayAmount < 0.15f)
        return;

    // fmodf keeps the position repeating, so the cloud loops across the screen
    float x1 = fmodf(simulationTime * 9.0f,          1450.0f) - 100;
    float x2 = fmodf(simulationTime * 6.0f + 500.0f, 1450.0f) - 100;
    float x3 = fmodf(simulationTime * 7.0f + 950.0f, 1450.0f) - 100;

    drawCloud(x1, 590);
    drawCloud(x2, 520);
    drawCloud(x3, 625);
}

// ---------------------------------------------------------------------
// CITY BUILDINGS
// ---------------------------------------------------------------------

// Draw one building. style = 0, 1 or 2 (different colors/looks)
// Done by: Argha Ghosh
void drawBuilding(float x, float width, float height, int style)
{
    float base = 290.0f;   // Y position where buildings start
    float r, g, b;         // Building color

    // Choose building color based on style (blends night -> day)
    if (style == 0)
    {
        r = mix(0.12f, 0.87f, dayAmount);
        g = mix(0.14f, 0.62f, dayAmount);
        b = mix(0.22f, 0.44f, dayAmount);
    }
    else if (style == 1)
    {
        r = mix(0.14f, 0.80f, dayAmount);
        g = mix(0.13f, 0.76f, dayAmount);
        b = mix(0.23f, 0.59f, dayAmount);
    }
    else
    {
        r = mix(0.10f, 0.60f, dayAmount);
        g = mix(0.16f, 0.70f, dayAmount);
        b = mix(0.25f, 0.83f, dayAmount);
    }

    // Main building body
    setColor(r, g, b);
    drawRect(x, base, width, height);

    // Building roof (slightly wider than the body)
    setColor(0.20f, 0.22f, 0.29f);
    drawRect(x - 5, base + height, width + 10, 10);

    // Extra decoration on the roof for style 1
    if (style == 1)
    {
        setColor(0.27f, 0.30f, 0.38f);
        drawRect(x + width * 0.35f, base + height + 10, width * 0.30f, 18);
    }

    // Windows: loop across (wx) and up (wy) the building
    for (float wx = x + 13; wx < x + width - 10; wx += 31)
    {
        for (float wy = base + 25; wy < base + height - 10; wy += 39)
        {
            // Windows look yellow/lit at night, light blue in the day
            float windowR = mix(1.0f,  0.42f, dayAmount);
            float windowG = mix(0.76f, 0.65f, dayAmount);
            float windowB = mix(0.25f, 0.83f, dayAmount);

            setColor(windowR, windowG, windowB);
            drawRect(wx, wy, 16, 23);
        }
    }

    // Building entrance (door)
    setColor(0.17f, 0.18f, 0.22f);
    drawRect(x + width * 0.42f, base, width * 0.18f, 39);
}

// Place all 8 buildings: drawBuilding(x, width, height, style)
// Done by: Argha Ghosh
void drawCityBuildings()
{
    drawBuilding(10,   125, 170, 0);
    drawBuilding(155,  145, 235, 1);
    drawBuilding(320,  120, 150, 2);
    drawBuilding(460,  150, 205, 0);
    drawBuilding(630,  130, 180, 2);
    drawBuilding(780,  155, 240, 1);
    drawBuilding(955,  130, 175, 0);
    drawBuilding(1100, 145, 215, 2);
}

// ---------------------------------------------------------------------
// TREES
// ---------------------------------------------------------------------

// Draw one tree: brown trunk + 3 green circles for leaves
// Done by: Argha Ghosh
void drawTree(float x, float y)
{
    // Trunk
    setColor(0.35f, 0.19f, 0.09f);
    drawRect(x - 5, y, 10, 48);

    // Leaves (darker at night)
    setColor(mix(0.04f, 0.10f, dayAmount),
             mix(0.20f, 0.57f, dayAmount),
             mix(0.11f, 0.20f, dayAmount));

    drawCircle(x,      y + 60, 24);   // Top leaf
    drawCircle(x - 17, y + 48, 19);   // Left leaf
    drawCircle(x + 17, y + 48, 19);   // Right leaf
}

// Place 4 trees
// Done by: Argha Ghosh
void drawTrees()
{
    drawTree(100,  290);
    drawTree(370,  290);
    drawTree(670,  290);
    drawTree(1080, 290);
}

// ---------------------------------------------------------------------
// STREETLIGHTS
// ---------------------------------------------------------------------

// Draw one streetlight; its glow appears at night
// Done by: Argha Ghosh
void drawStreetLight(float x)
{
    // Pole and arm
    setColor(0.20f, 0.22f, 0.25f);
    drawRect(x,      ROAD_TOP + 15,  7,  105);   // Vertical pole
    drawRect(x - 20, ROAD_TOP + 115, 28, 7);     // Horizontal arm

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Glow: visible only at night
    setColorA(1.0f, 0.83f, 0.30f, 0.85f * (1.0f - dayAmount));
    drawCircle(x - 15, ROAD_TOP + 110, 17);

    // Bulb
    setColor(1.0f, 0.96f, 0.75f);
    drawCircle(x - 15, ROAD_TOP + 110, 6);

    glDisable(GL_BLEND);
}

// Place 3 streetlights
// Done by: Argha Ghosh
void drawStreetLights()
{
    drawStreetLight(235);
    drawStreetLight(580);
    drawStreetLight(1100);
}

// ---------------------------------------------------------------------
// ROAD
// ---------------------------------------------------------------------

// Done by: Argha Ghosh
void drawRoad()
{
    // Sidewalk above the road
    setColor(0.60f, 0.63f, 0.66f);
    drawRect(0, ROAD_TOP, SCREEN_W, 21);

    // Main road (dark gray)
    setColor(0.15f, 0.16f, 0.19f);
    drawRect(0, ROAD_Y, SCREEN_W, ROAD_H);

    // White border lines at the road's bottom and top edge
    setColor(0.88f, 0.89f, 0.91f);
    drawRect(0, ROAD_Y,            SCREEN_W, 3);
    drawRect(0, ROAD_TOP - 3,      SCREEN_W, 3);

    // Yellow dashed center line
    setColor(1.0f, 0.87f, 0.23f);
    for (int x = 0; x < SCREEN_W; x += 115)
    {
        drawRect(x, ROAD_Y + 80, 58, 5);
    }

    // Zebra crossing: 7 white stripes
    setColor(0.94f, 0.95f, 0.97f);
    for (int i = 0; i < 7; i++)
    {
        drawRect(865 + i * 17, ROAD_Y + 12, 9, 140);
    }

    // Stop line (white vertical line where cars stop)
    setColor(1.0f, 1.0f, 1.0f);
    drawRect(STOP_LINE, ROAD_Y, 5, ROAD_H);
}

// Draw the whole city (order matters: back to front)
// Done by: Argha Ghosh
void drawCity()
{
    drawSky();
    drawClouds();
    drawCityBuildings();
    drawTrees();
    drawStreetLights();
    drawRoad();
}

// =====================================================================
// MEMBER 1: ARGHA GHOSH (NEW SCENARIO)
// RAINY SCENARIO SIMULATION
// (Rain control, automatic cloud density, arrow keys and rain status)
// =====================================================================

// ---------------------------------------------------------------------
// RAIN CONTROL
// ---------------------------------------------------------------------

// Make the rain stronger (+) or weaker (-), always between 10% and 100%
// Done by: Argha Ghosh
void changeRain(int percent)
{
    if (!rainyMode)
        return;   // Rain control works only in the rainy scenario

    rainPercent += percent;

    if (rainPercent < 10)  rainPercent = 10;
    if (rainPercent > 100) rainPercent = 100;
}

// Return the rain strength as text
// Done by: Argha Ghosh
const char* getRainName()
{
    if (rainPercent <= 30) return "LIGHT";
    if (rainPercent <= 70) return "MODERATE";
    return "HEAVY";
}

// AUTOMATIC CLOUD DENSITY: more rain = more clouds
// 10% rain gives about 5 clouds, 100% rain gives 20 clouds
// Done by: Argha Ghosh
float getCloudDensity(float rain)
{
    return mix(3.5f, (float)MAX_RAIN_CLOUDS, rain);
}

// ---------------------------------------------------------------------
// RAIN KEYS
// ---------------------------------------------------------------------

// Arrow keys: UP = more rain, DOWN = less rain
// Done by: Argha Ghosh
void specialKeys(int key, int x, int y)
{
    (void)x;
    (void)y;

    if (key == GLUT_KEY_UP)
        changeRain(10);
    else if (key == GLUT_KEY_DOWN)
        changeRain(-10);

    glutPostRedisplay();
}

// ---------------------------------------------------------------------
// RAIN STATUS
// ---------------------------------------------------------------------

// Extra information shown only in the rainy scenario
// Done by: Argha Ghosh
void drawRainPanel()
{
    char buffer[60];

    // Rain strength and number of clouds (top bar)
    setColor(0.55f, 0.82f, 1.0f);
    sprintf(buffer, "RAIN: %d%% %s", rainPercent, getRainName());
    drawText(750, 677, buffer);

    sprintf(buffer, "CLOUDS: %d", (int)(getCloudDensity(rainPercent / 100.0f) + 0.5f));
    drawText(980, 677, buffer);

    // Rain keys (bottom bar)
    setColor(0.80f, 0.87f, 0.96f);
    drawText(808, 12, "| UP/DOWN: MORE/LESS RAIN | W: RAIN OFF");
}

// =====================================================================
// MEMBER 2: ASHFAQ KHANDAKER
// VEHICLE DESIGN AND ANIMATION
// =====================================================================

// ---------------------------------------------------------------------
// ROTATING WHEELS
// ---------------------------------------------------------------------

// Draw one wheel centered at (x, y)
// Done by: Ashfaq Khandaker
void drawWheel(float x, float y)
{
    // Outer black tire
    setColor(0.035f, 0.04f, 0.05f);
    drawCircle(x, y, 12);

    // Inner silver rim
    setColor(0.68f, 0.70f, 0.73f);
    drawCircle(x, y, 6);

    // Spokes (rotate with the wheel)
    glPushMatrix();                       // Save current position
    glTranslatef(x, y, 0);                // Move origin to wheel center
    glRotatef(wheelRotation, 0, 0, 1);    // Rotate by current wheel angle

    setColor(0.17f, 0.18f, 0.20f);

    // 4 lines, each turned 45 degrees more than the previous one
    for (int i = 0; i < 4; i++)
    {
        glRotatef(45, 0, 0, 1);
        drawLine(-5, 0, 5, 0);
    }

    glPopMatrix();                        // Restore saved position
}

// ---------------------------------------------------------------------
// CAR DESIGN
// ---------------------------------------------------------------------

// Draw one car at (x, y). index chooses the car color.
// Done by: Ashfaq Khandaker
void drawCar(float x, float y, int index)
{
    glPushMatrix();            // Save position
    glTranslatef(x, y, 0);     // Everything below is drawn relative to the car

    // Car shadow (transparent black ellipse on the road)
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    setColorA(0.0f, 0.0f, 0.0f, 0.30f);
    drawEllipse(40, -2, 46, 6);

    glDisable(GL_BLEND);

    // Main car body (colored polygon)
    setColor(carColors[index][0], carColors[index][1], carColors[index][2]);

    glBegin(GL_POLYGON);
    glVertex2f(0,  9);
    glVertex2f(5,  25);
    glVertex2f(17, 31);
    glVertex2f(48, 31);
    glVertex2f(64, 23);
    glVertex2f(76, 18);
    glVertex2f(76, 7);
    glVertex2f(0,  7);
    glEnd();

    // Car roof (dark cabin shape)
    setColor(0.16f, 0.24f, 0.33f);

    glBegin(GL_POLYGON);
    glVertex2f(15, 29);
    glVertex2f(22, 47);
    glVertex2f(48, 47);
    glVertex2f(62, 29);
    glEnd();

    // Window glass (two light-blue windows)
    setColor(0.60f, 0.83f, 0.96f);

    glBegin(GL_QUADS);
    // Rear window
    glVertex2f(20, 31);
    glVertex2f(25, 43);
    glVertex2f(34, 43);
    glVertex2f(34, 31);
    // Front window
    glVertex2f(38, 31);
    glVertex2f(38, 43);
    glVertex2f(46, 43);
    glVertex2f(57, 31);
    glEnd();

    // Door line
    setColor(0.10f, 0.10f, 0.12f);
    drawLine(36, 10, 36, 29);

    // Door handle
    setColor(0.88f, 0.90f, 0.92f);
    drawRect(40, 23, 7, 2);

    // Front headlight (yellow)
    setColor(1.0f, 0.96f, 0.62f);
    drawRect(71, 17, 5, 6);

    // Rear light (red)
    setColor(0.95f, 0.08f, 0.06f);
    drawRect(0, 15, 4, 8);

    // Two wheels (rear and front)
    drawWheel(17, 8);
    drawWheel(58, 8);

    // Headlight beam: shown when it is getting dark
    if (dayAmount < 0.70f)
    {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

        // Darker environment = stronger beam
        setColorA(1.0f, 0.93f, 0.55f, (0.70f - dayAmount) * 0.40f);

        // Triangle light beam in front of the car
        glBegin(GL_TRIANGLES);
        glVertex2f(75,  19);
        glVertex2f(155, 55);
        glVertex2f(155, -15);
        glEnd();

        glDisable(GL_BLEND);
    }

    glPopMatrix();   // Restore position
}

// ---------------------------------------------------------------------
// FIND NEAREST VEHICLE AHEAD
// ---------------------------------------------------------------------

// Returns the distance from car 'index' to the closest car in front of it
// Done by: Ashfaq Khandaker
float getNearestCarAhead(int index)
{
    float nearest = LOOP_DISTANCE;   // Start with a very large distance

    for (int j = 0; j < MAX_CARS; j++)
    {
        // Skip the car itself
        if (j == index)
            continue;

        // Distance from this car to car j
        float distance = carPositions[j] - carPositions[index];

        // If car j is behind, add the loop length to treat it as "ahead after wrap"
        if (distance <= 0)
            distance += LOOP_DISTANCE;

        // Keep the smallest distance
        if (distance < nearest)
            nearest = distance;
    }

    return nearest;
}

// ---------------------------------------------------------------------
// VEHICLE MOVEMENT AND BRAKING
// ---------------------------------------------------------------------

// Update the speed and position of every car. dt = time since last frame (seconds)
// Done by: Ashfaq Khandaker
void updateCars(float dt)
{
    const float maximumSpeed = 125.0f;   // Top speed of a car
    const float acceleration = 220.0f;   // How fast speed changes
    const float minimumGap   = 64.0f;    // Cars never get closer than this (same queue as 1.00x speed)

    for (int i = 0; i < MAX_CARS; i++)
    {
        // The speed this car WANTS to reach
        float desiredSpeed = maximumSpeed * simulationSpeed;

        // ------------ RED: cars brake and stop ------------
        if (trafficSignal == 0)
        {
            if (carPositions[i] < STOP_POSITION)
            {
                // Distance left until the stopping point
                float remaining = STOP_POSITION - carPositions[i];

                // Highest speed that still lets the car stop in time
                float brakingSpeed = sqrtf(2.0f * acceleration * remaining);

                if (desiredSpeed > brakingSpeed)
                    desiredSpeed = brakingSpeed;
            }
            else if (carPositions[i] < STOP_LINE)
            {
                // Car is between stopping point and line: stay stopped
                desiredSpeed = 0.0f;
            }
            // Cars already past the line keep going
        }

        // ------------ YELLOW: cars slow down ------------
        else if (trafficSignal == 2)
        {
            // Limit speed to 35% of the normal speed
            float slowSpeed = maximumSpeed * simulationSpeed * 0.35f;

            if (desiredSpeed > slowSpeed)
                desiredSpeed = slowSpeed;

            if (carPositions[i] < STOP_POSITION)
            {
                float remaining = STOP_POSITION - carPositions[i];

                // Start braking only when closer than 110 px to the stop point
                if (remaining < 110.0f)
                {
                    float brakingSpeed = sqrtf(2.0f * acceleration * remaining);

                    if (desiredSpeed > brakingSpeed)
                        desiredSpeed = brakingSpeed;
                }
            }
            else if (carPositions[i] < STOP_LINE)
            {
                desiredSpeed = 0.0f;
            }
        }

        // ------------ GREEN: cars move normally ------------
        // (nothing to change, desiredSpeed stays at the maximum)

        // Keep a safe distance from the car ahead
        float gap = getNearestCarAhead(i);

        if (gap < 100.0f)
        {
            // The closer the car ahead, the slower we go
            float followingSpeed = (gap - 85.0f) * 1.5f;

            followingSpeed = clampValue(followingSpeed, 0.0f, maximumSpeed);

            if (followingSpeed < desiredSpeed)
                desiredSpeed = followingSpeed;
        }

        // Find the car directly in front on the screen (-1 = no car in front).
        // Needed at high speed, because fast cars must start braking earlier.
        int front = -1;

        for (int j = 0; j < MAX_CARS; j++)
        {
            if (carPositions[j] > carPositions[i] &&
                (front == -1 || carPositions[j] < carPositions[front]))
                front = j;
        }

        if (front != -1)
        {
            // Free distance left before the minimum gap
            float freeGap = carPositions[front] - carPositions[i] - minimumGap;

            if (freeGap < 0.0f)
                freeGap = 0.0f;

            // Highest speed that still lets this car stop behind the front car
            float safeSpeed = sqrtf(carSpeeds[front] * carSpeeds[front] +
                                    2.0f * acceleration * freeGap);

            if (desiredSpeed > safeSpeed)
                desiredSpeed = safeSpeed;
        }

        // Smoothly change current speed toward desired speed
        float change = acceleration * dt;

        if (carSpeeds[i] < desiredSpeed)
        {
            // Speed up (but do not go over desired speed)
            carSpeeds[i] += change;

            if (carSpeeds[i] > desiredSpeed)
                carSpeeds[i] = desiredSpeed;
        }
        else
        {
            // Slow down (but do not go under desired speed)
            carSpeeds[i] -= change;

            if (carSpeeds[i] < desiredSpeed)
                carSpeeds[i] = desiredSpeed;
        }

        // Move the car: distance = speed x time
        float oldPosition = carPositions[i];
        carPositions[i] += carSpeeds[i] * dt;

        // Never drive into the car in front (and never move backward)
        if (front != -1 && carPositions[i] > carPositions[front] - minimumGap)
        {
            carPositions[i] = carPositions[front] - minimumGap;

            if (carPositions[i] < oldPosition)
                carPositions[i] = oldPosition;

            if (carSpeeds[i] > carSpeeds[front])
                carSpeeds[i] = carSpeeds[front];
        }

        // When the car leaves the right side, put it back on the left side
        if (carPositions[i] > SCREEN_W + 50)
        {
            carPositions[i] = -180.0f;
            carSpeeds[i] = 0.0f;

            // If another car is still near the start, wait behind it
            for (int j = 0; j < MAX_CARS; j++)
            {
                if (j != i && carPositions[j] - minimumGap < carPositions[i])
                    carPositions[i] = carPositions[j] - minimumGap;
            }
        }
    }

    // Rotate wheels (negative = clockwise, matching forward movement)
    wheelRotation -= 160.0f * dt * simulationSpeed;
}

// Draw all cars on the road
// Done by: Ashfaq Khandaker
void drawCars()
{
    for (int i = 0; i < MAX_CARS; i++)
    {
        drawCar(carPositions[i], ROAD_Y + 45, i);
    }
}

// =====================================================================
// MEMBER 3: ESMAIL AKASH
// MANUAL TRAFFIC SIGNAL SYSTEM
// =====================================================================

// ---------------------------------------------------------------------
// TRAFFIC LIGHT DRAWING
// ---------------------------------------------------------------------

// Done by: Esmail Akash
void drawTrafficSignal()
{
    // Signal pole
    setColor(0.20f, 0.21f, 0.24f);
    drawRect(800, ROAD_TOP + 12, 9, 160);

    // Signal box (housing)
    setColor(0.045f, 0.05f, 0.07f);
    drawRect(775, ROAD_TOP + 110, 60, 126);

    // Signal box border
    setColor(0.45f, 0.47f, 0.50f);

    glBegin(GL_LINE_LOOP);
    glVertex2f(775, ROAD_TOP + 110);
    glVertex2f(835, ROAD_TOP + 110);
    glVertex2f(835, ROAD_TOP + 236);
    glVertex2f(775, ROAD_TOP + 236);
    glEnd();

    // RED light (bright if active, dim otherwise)
    if (trafficSignal == 0)
        setColor(1.0f, 0.04f, 0.04f);
    else
        setColor(0.30f, 0.04f, 0.04f);

    drawCircle(805, ROAD_TOP + 215, 16);

    // YELLOW light
    if (trafficSignal == 2)
        setColor(1.0f, 0.82f, 0.03f);
    else
        setColor(0.30f, 0.24f, 0.02f);

    drawCircle(805, ROAD_TOP + 173, 16);

    // GREEN light
    if (trafficSignal == 1)
        setColor(0.05f, 1.0f, 0.13f);
    else
        setColor(0.02f, 0.27f, 0.05f);

    drawCircle(805, ROAD_TOP + 131, 16);
}

// ---------------------------------------------------------------------
// MANUAL SIGNAL CONTROL
// ---------------------------------------------------------------------

// Change the signal (0 = RED, 1 = GREEN, 2 = YELLOW)
// Done by: Esmail Akash
void setTrafficSignal(int signal)
{
    // Ignore wrong values
    if (signal < 0 || signal > 2)
        return;

    trafficSignal = signal;
}

// Return the name of the current signal as text
// Done by: Esmail Akash
const char* getSignalName()
{
    if (trafficSignal == 0) return "RED";
    if (trafficSignal == 1) return "GREEN";
    return "YELLOW";
}

// =====================================================================
// MEMBER 3: ESMAIL AKASH (NEW SCENARIO)
// RAINY NIGHT - PLOT AND BUILDINGS
// (New building shapes and their windows, which light up at night.
// These buildings are also used in the rainy day.)
// =====================================================================

// ---------------------------------------------------------------------
// NEW BUILDINGS (4 new shapes, each with its own pattern)
// ---------------------------------------------------------------------

// Wall color that changes between night and day
// Done by: Esmail Akash
void setWallColor(float r, float g, float b)
{
    setColor(mix(r * 0.22f, r, dayAmount),
             mix(g * 0.24f, g, dayAmount),
             mix(b * 0.34f, b, dayAmount));
}

// Window color: warm light at night, gray-blue glass in the day
// Done by: Esmail Akash
void setRainyWindowColor()
{
    setColor(mix(1.0f,  0.50f, dayAmount),
             mix(0.80f, 0.64f, dayAmount),
             mix(0.38f, 0.74f, dayAmount));
}

// Draw the upper half of a circle (used for domes and arches)
// Done by: Esmail Akash
void drawHalfCircle(float x, float y, float radius)
{
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(x, y);

    for (int i = 0; i <= 30; i++)
    {
        float angle = PI * i / 30;
        glVertex2f(x + cosf(angle) * radius, y + sinf(angle) * radius);
    }

    glEnd();
}

// SHAPE 1: Step tower - 3 blocks that get smaller, with long window strips
// Done by: Esmail Akash
void drawStepTower(float x, float width, float height)
{
    float base  = 290.0f;
    float stepH = height / 3.0f;

    for (int i = 0; i < 3; i++)
    {
        float blockX = x + i * width * 0.14f;
        float blockW = width - i * width * 0.28f;
        float blockY = base + i * stepH;

        // Block and its top edge
        setWallColor(0.55f, 0.50f, 0.62f);
        drawRect(blockX, blockY, blockW, stepH);
        setWallColor(0.36f, 0.32f, 0.44f);
        drawRect(blockX - 3, blockY + stepH - 6, blockW + 6, 6);

        // Long vertical window strips
        int   strips = 6 - i * 2 + (i == 2 ? 1 : 0);   // 6, 4, 3 strips
        float gap    = blockW / strips;
        float bottom = (i == 0) ? 46.0f : 10.0f;       // Leave space for the door

        setRainyWindowColor();
        for (int s = 0; s < strips; s++)
            drawRect(blockX + gap * s + gap * 0.3f, blockY + bottom,
                     gap * 0.4f, stepH - bottom - 14);
    }

    // Antenna with a red light
    setColor(0.25f, 0.26f, 0.31f);
    drawRect(x + width / 2 - 2, base + height, 4, 34);
    setColor(0.95f, 0.15f, 0.12f);
    drawCircle(x + width / 2, base + height + 36, 4);

    // Door
    setColor(0.15f, 0.15f, 0.20f);
    drawRect(x + width / 2 - 13, base, 26, 36);
}

// SHAPE 2: Dome building - round roof, round windows and stripes
// Done by: Esmail Akash
void drawDomeBuilding(float x, float width, float height)
{
    float base   = 290.0f;
    float center = x + width / 2;
    float radius = width * 0.42f;
    float wallH  = height - radius;

    // Dome with a small pole
    setWallColor(0.24f, 0.52f, 0.52f);
    drawHalfCircle(center, base + wallH, radius);
    drawRect(center - 2, base + height - 2, 4, 20);

    // Main wall
    setWallColor(0.72f, 0.68f, 0.58f);
    drawRect(x, base, width, wallH);

    // Edge under the dome
    setWallColor(0.42f, 0.40f, 0.36f);
    drawRect(x - 5, base + wallH - 4, width + 10, 9);

    // Rows of round windows with a stripe under each row
    for (float wy = base + 62; wy < base + wallH - 14; wy += 36)
    {
        setWallColor(0.52f, 0.48f, 0.42f);
        drawRect(x, wy - 19, width, 4);

        for (int i = 0; i < 4; i++)
        {
            float wx = x + width * (i + 0.5f) / 4;

            setWallColor(0.42f, 0.40f, 0.36f);
            drawCircle(wx, wy, 12, 24);
            setRainyWindowColor();
            drawCircle(wx, wy, 9, 24);
        }
    }

    // Arch door
    setColor(0.17f, 0.16f, 0.18f);
    drawRect(center - 13, base, 26, 22);
    drawHalfCircle(center, base + 22, 13);
}

// SHAPE 3: Glass tower - sloped roof and X pattern
// Done by: Esmail Akash
void drawGlassTower(float x, float width, float height)
{
    float base  = 290.0f;
    float leftH = height - 48.0f;   // Left side is lower than the right side

    // Glass body with a sloped top
    setWallColor(0.32f, 0.48f, 0.60f);
    glBegin(GL_POLYGON);
    glVertex2f(x,         base);
    glVertex2f(x + width, base);
    glVertex2f(x + width, base + height);
    glVertex2f(x,         base + leftH);
    glEnd();

    // Wide glass windows
    for (float wy = base + 48; wy < base + leftH - 22; wy += 30)
    {
        setRainyWindowColor();
        drawRect(x + 9, wy, width - 18, 15);

        // Lines that divide the glass
        setWallColor(0.22f, 0.34f, 0.44f);
        for (int i = 1; i < 5; i++)
            drawRect(x + width * i / 5 - 2, wy, 4, 15);
    }

    // X pattern and frame in front of the glass
    glLineWidth(3.0f);
    setWallColor(0.82f, 0.87f, 0.90f);

    float half = (leftH - 40) / 2;
    for (int i = 0; i < 2; i++)
    {
        float y1 = base + 40 + half * i;
        drawLine(x, y1, x + width, y1 + half);
        drawLine(x + width, y1, x, y1 + half);
    }

    drawLine(x, base + 40, x + width, base + 40);
    drawLine(x, base + leftH, x + width, base + height);
    glLineWidth(1.0f);   // Back to the normal line width

    // Glass door
    setColor(0.12f, 0.17f, 0.22f);
    drawRect(x + width / 2 - 18, base, 36, 32);
    setWallColor(0.82f, 0.87f, 0.90f);
    drawRect(x + width / 2 - 1, base, 2, 32);
}

// SHAPE 4: Brick house - triangle roof, brick pattern and arch windows
// Done by: Esmail Akash
void drawBrickHouse(float x, float width, float height)
{
    float base  = 290.0f;
    float wallH = height - 50.0f;

    // Chimney (drawn first, so the roof covers its lower part)
    setWallColor(0.42f, 0.22f, 0.18f);
    drawRect(x + width * 0.74f, base + wallH, 16, 48);

    // Brick wall
    setWallColor(0.66f, 0.34f, 0.27f);
    drawRect(x, base, width, wallH);

    // Brick pattern: every second row is shifted
    setWallColor(0.52f, 0.25f, 0.20f);
    int row = 0;
    for (float by = base; by < base + wallH; by += 10)
    {
        drawRect(x, by, width, 1.5f);

        float shift = (row % 2 == 0) ? 0.0f : 11.0f;
        for (float bx = x + shift; bx < x + width; bx += 22)
            drawRect(bx, by, 1.5f, 10);

        row++;
    }

    // Triangle roof
    setWallColor(0.28f, 0.27f, 0.33f);
    glBegin(GL_TRIANGLES);
    glVertex2f(x - 9,         base + wallH);
    glVertex2f(x + width + 9, base + wallH);
    glVertex2f(x + width / 2, base + height);
    glEnd();

    // Arch windows
    for (float wy = base + 50; wy < base + wallH - 32; wy += 44)
    {
        for (int i = 0; i < 3; i++)
        {
            float wx = x + width * (i + 0.5f) / 3;

            // White frame
            setWallColor(0.86f, 0.82f, 0.76f);
            drawRect(wx - 11, wy - 2, 22, 18);
            drawHalfCircle(wx, wy + 16, 11);

            // Glass
            setRainyWindowColor();
            drawRect(wx - 8, wy, 16, 16);
            drawHalfCircle(wx, wy + 16, 8);
        }
    }

    // Door
    setColor(0.20f, 0.12f, 0.09f);
    drawRect(x + width / 2 - 12, base, 24, 36);
}

// Place the 8 new buildings: (x, width, height)
// Done by: Esmail Akash
void drawRainyBuildings()
{
    drawDomeBuilding(10,  125, 190);
    drawStepTower(155,    145, 235);
    drawBrickHouse(322,   116, 175);
    drawGlassTower(460,   150, 240);
    drawDomeBuilding(630, 130, 205);
    drawGlassTower(780,   155, 215);
    drawBrickHouse(957,   126, 200);
    drawStepTower(1100,   95,  225);
}

// =====================================================================
// MEMBER 4: MURSHED AHMED (NEW SCENARIO)
// RAINY DAY - PLOT AND WEATHER
// (Sky, clouds, puddles and rain. They are also used in the rainy night.)
// =====================================================================

// ---------------------------------------------------------------------
// RAINY SKY
// ---------------------------------------------------------------------

// Done by: Murshed Ahmed
void drawRainySky()
{
    // Heavier rain makes the sky darker
    float light = mix(1.08f, 0.78f, rainAmount);

    // Gray sky in the day, dark blue-gray sky at night
    drawGradientRect(0, 290, SCREEN_W, 410,
                     mix(0.05f, 0.40f, dayAmount) * light,
                     mix(0.06f, 0.46f, dayAmount) * light,
                     mix(0.11f, 0.53f, dayAmount) * light,
                     mix(0.12f, 0.68f, dayAmount) * light,
                     mix(0.14f, 0.73f, dayAmount) * light,
                     mix(0.21f, 0.78f, dayAmount) * light);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Sun and moon look weak behind the rain
    float visible = 0.65f * (1.0f - rainAmount);

    // Pale sun (day)
    setColorA(1.0f, 0.93f, 0.70f, visible * dayAmount * 0.4f);
    drawCircle(1030, 580, 50);
    setColorA(1.0f, 0.93f, 0.70f, visible * dayAmount);
    drawCircle(1030, 580, 33);

    // Pale moon (night)
    setColorA(0.80f, 0.84f, 0.95f, visible * (1.0f - dayAmount) * 0.3f);
    drawCircle(1030, 580, 46);
    setColorA(0.80f, 0.84f, 0.95f, visible * (1.0f - dayAmount));
    drawCircle(1030, 580, 31);

    glDisable(GL_BLEND);
}

// ---------------------------------------------------------------------
// RAIN CLOUDS (visible in both day and night)
// ---------------------------------------------------------------------

// Draw one rain cloud. shade makes some clouds lighter or darker.
// Done by: Murshed Ahmed
void drawRainCloud(float x, float y, float size, float shade)
{
    // Heavier rain = darker clouds
    float dark = shade * mix(1.10f, 0.80f, rainAmount);

    glPushMatrix();
    glTranslatef(x, y, 0);
    glScalef(size, size, 1);

    // Dark lower part of the cloud
    setColor(mix(0.17f, 0.42f, dayAmount) * dark,
             mix(0.19f, 0.46f, dayAmount) * dark,
             mix(0.27f, 0.52f, dayAmount) * dark);
    drawEllipse(35, -9, 50, 14);

    // Main part of the cloud
    setColor(mix(0.23f, 0.58f, dayAmount) * dark,
             mix(0.26f, 0.62f, dayAmount) * dark,
             mix(0.35f, 0.68f, dayAmount) * dark);
    drawCircle(0,  0,  17);
    drawCircle(20, 11, 22);
    drawCircle(46, 13, 24);
    drawCircle(70, 1,  17);
    drawRect(0, -13, 70, 20);

    glPopMatrix();
}

// Draw the clouds. The number of clouds depends on the rain.
// Done by: Murshed Ahmed
void drawRainClouds()
{
    float density = getCloudDensity(rainAmount);

    for (int i = 0; i < MAX_RAIN_CLOUDS; i++)
    {
        // 1 = cloud fully visible, 0 = no cloud.
        // The last cloud grows or shrinks, so clouds do not pop suddenly.
        float grow = clampValue(density - i, 0.0f, 1.0f);

        if (grow <= 0.0f)
            break;

        // Different start place, height, speed and size for every cloud
        float start = (float)((i * 577) % 1500);
        float speed = 7.0f + (i * 5) % 9;
        float x     = fmodf(simulationTime * speed + start, 1500.0f) - 220.0f;
        float y     = 555.0f + (i * 37) % 75;
        float size  = 1.15f + ((i * 7) % 10) * 0.08f;
        float shade = 0.88f + ((i * 3) % 7) * 0.04f;

        drawRainCloud(x, y, size * grow, shade);
    }
}

// ---------------------------------------------------------------------
// WET ROAD AND RAIN DROPS
// ---------------------------------------------------------------------

// Puddles and small water rings on the road
// Done by: Murshed Ahmed
void drawWetRoad()
{
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Puddles become larger when the rain is heavier
    float size = mix(0.55f, 1.15f, rainAmount);

    setColorA(mix(0.28f, 0.58f, dayAmount),
              mix(0.33f, 0.66f, dayAmount),
              mix(0.46f, 0.75f, dayAmount), 0.38f);

    drawEllipse(130,  ROAD_Y + 28,  70 * size, 9 * size);
    drawEllipse(400,  ROAD_Y + 122, 85 * size, 9 * size);
    drawEllipse(620,  ROAD_Y + 24,  80 * size, 10 * size);
    drawEllipse(1090, ROAD_Y + 120, 75 * size, 9 * size);
    drawEllipse(1060, ROAD_Y + 26,  60 * size, 8 * size);

    // Water rings: each ring grows, fades out, then starts at a new place
    int rings = (int)(MAX_RINGS * rainAmount);

    for (int i = 0; i < rings; i++)
    {
        float life  = simulationTime * 1.8f + i * 0.37f;
        int   turn  = (int)life;       // How many times this ring has restarted
        float phase = life - turn;     // 0 = new ring, 1 = finished ring

        float x = (float)((i * 211 + (turn % 1000) * 367) % SCREEN_W);
        float y = ROAD_Y + 8 + (i * 53 + (turn % 1000) * 97) % 148;

        setColorA(0.80f, 0.88f, 0.96f, 0.55f * (1.0f - phase));

        glBegin(GL_LINE_LOOP);
        for (int k = 0; k < 16; k++)
        {
            float angle = 2.0f * PI * k / 16;
            glVertex2f(x + cosf(angle) * (2 + 9 * phase),
                       y + sinf(angle) * (1 + 3 * phase));
        }
        glEnd();
    }

    glDisable(GL_BLEND);
}

// Falling rain. More rain = more drops, longer and brighter.
// Done by: Murshed Ahmed
void drawRain()
{
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    int   drops  = (int)(MAX_RAIN_DROPS * rainAmount);
    float length = mix(11.0f, 22.0f, rainAmount);

    setColorA(mix(0.66f, 0.90f, dayAmount),
              mix(0.76f, 0.95f, dayAmount),
              mix(0.92f, 1.00f, dayAmount),
              mix(0.40f, 0.62f, rainAmount));

    glBegin(GL_LINES);
    for (int i = 0; i < drops; i++)
    {
        // Each drop has its own landing place and speed
        float landX = (float)((i * 389) % 1330) - 130.0f;
        float landY = ROAD_Y + 5 + (i * 151) % 170;
        float speed = 560.0f + (i * 71) % 260;

        // fmodf sends the drop back to the top after it lands
        float path   = 650.0f - landY;
        float fallen = fmodf(simulationTime * speed + (i * 263) % 700, path);

        float y = 650.0f - fallen;
        float x = landX + (y - landY) * 0.20f;   // Wind makes the rain slanted

        glVertex2f(x, y);
        glVertex2f(x + length * 0.20f, y + length);
    }
    glEnd();

    glDisable(GL_BLEND);
}

// Draw the whole rainy city (order matters: back to front)
// Done by: Murshed Ahmed
void drawRainyCity()
{
    drawRainySky();
    drawRainClouds();
    drawRainyBuildings();
    drawTrees();          // Same trees, lights and road as before
    drawStreetLights();
    drawRoad();
    drawWetRoad();
}

// =====================================================================
// MEMBER 4: MURSHED AHMED
// SIMULATION ENGINE AND USER INTERFACE
// =====================================================================

// ---------------------------------------------------------------------
// TOP DASHBOARD (status is shown here, not over the city)
// ---------------------------------------------------------------------

// Done by: Murshed Ahmed
void drawDashboard()
{
    // Semi-transparent dark bar at the top
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    setColorA(0.025f, 0.04f, 0.09f, 0.96f);
    drawRect(0, 645, SCREEN_W, 55);

    glDisable(GL_BLEND);

    // Project title
    setColor(0.25f, 0.85f, 1.0f);
    drawText(20, 677, "INTERACTIVE CITY TRAFFIC SIMULATION");

    // Normal text color for the status items
    setColor(0.90f, 0.93f, 1.0f);

    char buffer[120];   // Temporary text storage

    // Day / Night mode
    sprintf(buffer, "MODE: %s%s", rainyMode ? "RAINY " : "", dayAmount > 0.5f ? "DAY" : "NIGHT");
    drawText(20, 657, buffer);

    // Current signal name
    sprintf(buffer, "SIGNAL: %s", getSignalName());
    drawText(180, 657, buffer);

    // Traffic status text with matching color
    if (trafficSignal == 0)
    {
        setColor(1.0f, 0.30f, 0.30f);   // Red text
        drawText(390, 657, "TRAFFIC: STOPPING");
    }
    else if (trafficSignal == 1)
    {
        setColor(0.20f, 1.0f, 0.40f);   // Green text
        drawText(390, 657, "TRAFFIC: MOVING");
    }
    else
    {
        setColor(1.0f, 0.82f, 0.20f);   // Yellow text
        drawText(390, 657, "TRAFFIC: SLOWING");
    }

    // Back to normal text color
    setColor(0.90f, 0.93f, 1.0f);

    // Simulation speed
    sprintf(buffer, "SPEED: %.2fx", simulationSpeed);
    drawText(750, 657, buffer);

    // Running or paused
    sprintf(buffer, "STATUS: %s", paused ? "PAUSED" : "RUNNING");
    drawText(980, 657, buffer);
}

// ---------------------------------------------------------------------
// BOTTOM CONTROL BAR (shows the keyboard shortcuts)
// ---------------------------------------------------------------------

// Done by: Murshed Ahmed
void drawControlBar()
{
    // Semi-transparent dark bar at the bottom
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    setColorA(0.02f, 0.03f, 0.08f, 0.94f);
    drawRect(0, 0, SCREEN_W, 34);

    glDisable(GL_BLEND);

    // Shortcut text
    setColor(0.80f, 0.87f, 0.96f);
    drawText(15, 12,
        "1: RED | 2: YELLOW | 3: GREEN | SPACE: PAUSE | D: DAY | N: NIGHT | +/-: SPEED | R: RESET | H: HELP");
}

// ---------------------------------------------------------------------
// HELP SCREEN
// ---------------------------------------------------------------------

// Done by: Murshed Ahmed
void drawHelp()
{
    // Draw only when help is turned on (press H)
    if (!showHelp)
        return;

    // Dark help panel in the center
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    setColorA(0.015f, 0.025f, 0.08f, 0.97f);
    drawRect(350, 85, 500, 460);

    glDisable(GL_BLEND);

    // Help title
    setColor(0.25f, 0.85f, 1.0f);
    drawText(390, 510, "SIMULATION CONTROL CENTER");

    // Help lines
    setColor(0.93f, 0.95f, 1.0f);

    drawText(390, 465, "1 : RED - Vehicles stop");
    drawText(390, 433, "2 : YELLOW - Vehicles slow down");
    drawText(390, 401, "3 : GREEN - Vehicles move");

    drawText(390, 355, "SPACE : Pause / Resume");
    drawText(390, 323, "D     : Day mode");
    drawText(390, 291, "N     : Night mode");
    drawText(390, 259, "+ / - : Simulation speed");
    drawText(390, 227, "R     : Reset simulation");
    drawText(390, 195, "H     : Close help");
    drawText(390, 163, "ESC   : Exit application");
    drawText(390, 131, "W     : Rainy scenario on / off");
    drawText(390, 99,  "UP / DOWN : More / less rain (rainy scenario)");
}

// ---------------------------------------------------------------------
// RESET SIMULATION
// ---------------------------------------------------------------------

// Put everything back to the starting state (key R)
// Done by: Murshed Ahmed
void resetSimulation()
{
    paused   = false;
    showHelp = false;

    simulationSpeed = 1.0f;
    simulationTime  = 0.0f;

    // Back to day
    dayAmount       = 1.0f;
    targetDayAmount = 1.0f;

    // Start with red traffic light
    trafficSignal = 0;

    wheelRotation = 0.0f;

    // Back to the normal scenario with medium rain setting
    rainyMode   = false;
    rainPercent = 50;
    rainAmount  = 0.5f;

    // Original starting positions of the cars
    float startingPositions[MAX_CARS] = { -150.0f, 60.0f, 220.0f, 380.0f, 540.0f, 700.0f };

    for (int i = 0; i < MAX_CARS; i++)
    {
        carPositions[i] = startingPositions[i];
        carSpeeds[i]    = 0.0f;   // All cars stopped
    }
}

// ---------------------------------------------------------------------
// MAIN DISPLAY FUNCTION (called every frame to draw the scene)
// ---------------------------------------------------------------------

// Done by: Murshed Ahmed
void display()
{
    glClear(GL_COLOR_BUFFER_BIT);   // Clear the previous frame

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    if (rainyMode)
        drawRainyCity();   // Rainy scenario
    else
        drawCity();        // Sky, buildings, trees, lights, road

    drawTrafficSignal();   // Traffic light
    drawCars();            // All cars

    if (rainyMode)
        drawRain();        // Rain falls in front of the city and cars

    drawDashboard();       // Top status bar
    drawControlBar();      // Bottom shortcut bar

    if (rainyMode)
        drawRainPanel();   // Rain status and rain keys

    drawHelp();            // Help panel (only if H is pressed)

    glutSwapBuffers();     // Show the finished frame on the screen
}

// ---------------------------------------------------------------------
// ANIMATION TIMER (runs about every 16 ms = ~60 FPS)
// ---------------------------------------------------------------------

// Done by: Murshed Ahmed
void update(int value)
{
    (void)value;   // Not used (avoids compiler warning)

    static int previousTime = 0;   // Remembers the time of the last frame

    // Current time in milliseconds since program start
    int currentTime = glutGet(GLUT_ELAPSED_TIME);

    // Time passed since last frame, in seconds
    float dt = (currentTime - previousTime) / 1000.0f;

    previousTime = currentTime;

    // Prevent big jumps if the program lags
    dt = clampValue(dt, 0.0f, 0.05f);

    // Update only when not paused
    if (!paused)
    {
        // Advance time (used by clouds and stars)
        simulationTime += dt * simulationSpeed;

        // Smooth day/night change toward the target
        dayAmount = mix(dayAmount, targetDayAmount, clampValue(dt * 1.5f, 0.0f, 1.0f));

        // Smooth rain change toward the chosen rain strength
        rainAmount = mix(rainAmount, rainPercent / 100.0f, clampValue(dt * 2.0f, 0.0f, 1.0f));

        // Move the cars
        updateCars(dt);
    }

    glutPostRedisplay();             // Ask for a redraw
    glutTimerFunc(16, update, 0);    // Call update() again after 16 ms
}

// ---------------------------------------------------------------------
// KEYBOARD CONTROLS
// ---------------------------------------------------------------------

// Done by: Murshed Ahmed
void keyboard(unsigned char key, int x, int y)
{
    (void)x;   // Mouse position not used
    (void)y;

    switch (key)
    {
        // ESC: exit program
        case 27:
            exit(0);
            break;

        // SPACE: pause / resume
        case ' ':
            paused = !paused;
            break;

        // 1: RED signal
        case '1':
            setTrafficSignal(0);
            break;

        // 2: YELLOW signal
        case '2':
            setTrafficSignal(2);
            break;

        // 3: GREEN signal
        case '3':
            setTrafficSignal(1);
            break;

        // D: day mode
        case 'd':
        case 'D':
            targetDayAmount = 1.0f;
            break;

        // N: night mode
        case 'n':
        case 'N':
            targetDayAmount = 0.0f;
            break;

        // + (or =): increase speed, max 4x
        case '+':
        case '=':
            simulationSpeed += 0.25f;

            if (simulationSpeed > 4.0f)
                simulationSpeed = 4.0f;

            break;

        // - (or _): decrease speed, min 0.25x
        case '-':
        case '_':
            simulationSpeed -= 0.25f;

            if (simulationSpeed < 0.25f)
                simulationSpeed = 0.25f;

            break;

        // R: reset
        case 'r':
        case 'R':
            resetSimulation();
            break;

        // H: show / hide help
        case 'h':
        case 'H':
            showHelp = !showHelp;
            break;

        // W: rainy scenario on / off
        case 'w':
        case 'W':
            rainyMode = !rainyMode;
            break;
    }

    glutPostRedisplay();   // Redraw right after a key press
}

// ---------------------------------------------------------------------
// WINDOW RESIZE
// ---------------------------------------------------------------------

// Done by: Murshed Ahmed
void reshape(int width, int height)
{
    // Ignore invalid window sizes
    if (width <= 0 || height <= 0)
        return;

    // Use the whole window for drawing
    glViewport(0, 0, width, height);

    // 2D coordinate system: x from 0 to 1200, y from 0 to 700
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, SCREEN_W, 0, SCREEN_H);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

// =====================================================================
// MAIN FUNCTION (program starts here)
// =====================================================================

// Done by: Murshed Ahmed
int main(int argc, char** argv)
{
    // Start FreeGLUT
    glutInit(&argc, argv);

    // Double buffering (smooth animation) + RGB colors
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);

    // Window size and position
    glutInitWindowSize(SCREEN_W, SCREEN_H);
    glutInitWindowPosition(60, 30);

    // Create the window
    glutCreateWindow("Interactive City Traffic Simulation");

    // Background clear color (light blue)
    glClearColor(0.35f, 0.70f, 0.95f, 1.0f);

    // 2D project, so no depth test needed
    glDisable(GL_DEPTH_TEST);

    // Enable transparency
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Register callback functions
    glutDisplayFunc(display);       // Drawing
    glutReshapeFunc(reshape);       // Window resize
    glutKeyboardFunc(keyboard);     // Key presses
    glutSpecialFunc(specialKeys);   // Arrow keys (rain control)
    glutTimerFunc(16, update, 0);   // Animation timer

    // Start the program loop (never returns until exit)
    glutMainLoop();

    return 0;
}

// =====================================================================
// END OF PROJECT
// =====================================================================
