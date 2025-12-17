#include <GL/glut.h>
#include <bits/stdc++.h>
#include <windows.h>
#include <mmsystem.h>
#pragma comment(lib, "winmm.lib")
using namespace std;

const int WINDOW_WIDTH_DEF = 1024;
const int WINDOW_HEIGHT_DEF = 768;
int WINDOW_WIDTH = WINDOW_WIDTH_DEF;
int WINDOW_HEIGHT = WINDOW_HEIGHT_DEF;


int MAX_STARS = 3;
const int MAX_STARS_CAP = 10;

int getStarsRequired(int level) {
    if (level == 1) return 5;
    if (level == 2) return 7;
    if (level == 3) return 9;
    if (level == 4) return 11;
    return 11 + (level - 4) * 2;
}

int getMaxMisses(int level) {
    if (level <= 2) return 5;
    if (level <= 4) return 4;
    return 3;
}


float spawnAccumulator = 0.0f;
float spawnIntervalBase = 1.0f;
const size_t PARTICLE_POOL_MAX = 800;


enum GameState { MENU, PLAYING, LEVEL_COMPLETE, GAME_OVER };
GameState gameState = MENU;


struct Particle {
    float x, y, vx, vy, life, maxLife, size;
    float r, g, b, alpha;
};
vector<Particle> particles;

struct Player {
    float x, y, width, height, speed;
    float baseSpeed;
    bool movingLeft, movingRight;
    float wobble;
} player;


struct Star {
    float x, y, speed;
    bool active;
    float rotation, scale, pulse;
};
vector<Star> stars;

struct BackgroundStar {
    float x, y, size, twinkle, twinkleSpeed;
};
vector<BackgroundStar> bgStars;

struct Cloud {
    float x, y, width, opacity, speed;
};
vector<Cloud> clouds;


int currentLevel = 1, score = 0, starsCollected = 0, starsMissed = 0;
float gravityIncrease = 0.0f, gameTime = 0.0f;

struct ColorScheme {
    float bg[3], accent[3], text[3], warning[3];
} colors = {
    {0.02f, 0.02f, 0.08f}, {0.4f, 0.8f, 1.0f},
    {0.95f, 0.95f, 1.0f}, {1.0f, 0.3f, 0.4f}
};



void drawTextWithShadow(const char* text, float x, float y, void *font = GLUT_BITMAP_HELVETICA_18) {
    glColor4f(0.0f, 0.0f, 0.0f, 0.5f);
    glRasterPos2f(x + 2, y - 2);
    for (const char* p = text; *p; p++) glutBitmapCharacter(font, *p);
    glColor3fv(colors.text);
    glRasterPos2f(x, y);
    for (const char* p = text; *p; p++) glutBitmapCharacter(font, *p);
}

void drawLargeTextWithShadow(const char* text, float x, float y) {
    glColor4f(0.0f, 0.0f, 0.0f, 0.6f);
    glRasterPos2f(x + 3, y - 3);
    for (const char* p = text; *p; p++) glutBitmapCharacter(GLUT_BITMAP_TIMES_ROMAN_24, *p);
    glColor3fv(colors.text);
    glRasterPos2f(x, y);
    for (const char* p = text; *p; p++) glutBitmapCharacter(GLUT_BITMAP_TIMES_ROMAN_24, *p);
}

void drawGradientRect(float x, float y, float w, float h,
                      float r1, float g1, float b1, float a1,
                      float r2, float g2, float b2, float a2) {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glBegin(GL_QUADS);
    glColor4f(r1, g1, b1, a1);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glColor4f(r2, g2, b2, a2);
    glVertex2f(x + w, y + h);
    glVertex2f(x, y + h);
    glEnd();
    glDisable(GL_BLEND);
}

void drawRoundedRect(float x, float y, float w, float h, float radius,
                     float r, float g, float b, float a) {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(r, g, b, a);

    glBegin(GL_QUADS);
    glVertex2f(x + radius, y);
    glVertex2f(x + w - radius, y);
    glVertex2f(x + w - radius, y + h);
    glVertex2f(x + radius, y + h);
    glEnd();

    glBegin(GL_QUADS);
    glVertex2f(x, y + radius);
    glVertex2f(x + w, y + radius);
    glVertex2f(x + w, y + h - radius);
    glVertex2f(x, y + h - radius);
    glEnd();

    for (int corner = 0; corner < 4; corner++) {
        float cx = (corner == 0 || corner == 3) ? x + radius : x + w - radius;
        float cy = (corner < 2) ? y + radius : y + h - radius;
        float startAngle = corner * M_PI / 2;
        glBegin(GL_TRIANGLE_FAN);
        glVertex2f(cx, cy);
        for (int i = 0; i <= 8; i++) {
            float angle = startAngle + (i * M_PI / 2) / 8;
            glVertex2f(cx + cos(angle) * radius, cy + sin(angle) * radius);
        }
        glEnd();
    }
    glDisable(GL_BLEND);
}

void drawEnhancedStar(float cx, float cy, float size, float rotation,
                      float r, float g, float b, float glowIntensity = 1.0f) {
    glPushMatrix();
    glTranslatef(cx, cy, 0);
    glRotatef(rotation, 0, 0, 1);

    for (int layer = 4; layer >= 1; layer--) {
        float glowSize = size + layer * 6;
        float alpha = (0.2f / layer) * glowIntensity;
        glColor4f(r, g, b, alpha);
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE);
        glBegin(GL_TRIANGLE_FAN);
        glVertex2f(0, 0);
        for (int i = 0; i <= 10; i++) {
            float angle = i * 2.0f * M_PI / 10;
            float radius = (i % 2 == 0) ? glowSize : glowSize * 0.38f;
            glVertex2f(cos(angle) * radius, sin(angle) * radius);
        }
        glEnd();
    }

    glBegin(GL_TRIANGLE_FAN);
    glColor3f(1.0f, 1.0f, 0.95f);
    glVertex2f(0, 0);
    for (int i = 0; i <= 10; i++) {
        float angle = i * 2.0f * M_PI / 10;
        float radius = (i % 2 == 0) ? size : size * 0.38f;
        glColor3f(i % 2 == 0 ? r : r * 1.2f, i % 2 == 0 ? g : g * 1.2f, i % 2 == 0 ? b : b * 1.2f);
        glVertex2f(cos(angle) * radius, sin(angle) * radius);
    }
    glEnd();

    glColor3f(1.0f, 1.0f, 1.0f);
    glPointSize(4);
    glBegin(GL_POINTS);
    glVertex2f(0, 0);
    glEnd();

    glPointSize(2);
    for (int i = 0; i < 8; i++) {
        float angle = i * M_PI / 4;
        glColor4f(1.0f, 1.0f, 1.0f, 0.7f + 0.3f * sin(gameTime * 5 + i));
        glBegin(GL_POINTS);
        glVertex2f(cos(angle) * size * 0.6f, sin(angle) * size * 0.6f);
        glEnd();
    }

    glDisable(GL_BLEND);
    glPopMatrix();
}


void drawHeart(float x, float y, float size) {
    glColor3f(1.0f, 0.2f, 0.3f);
    glBegin(GL_TRIANGLE_STRIP);

    float segments = 100;
    for (int i = 0; i <= segments; i++) {
        float t = (i / segments) * 2 * M_PI;

        float sx = 16 * sin(t) * sin(t) * sin(t);
        float sy = 13 * cos(t) - 5 * cos(2*t) - 2 * cos(3*t) - cos(4*t);

        float px = x + (sx / 12.0f) * size;
        float py = y + (sy / 12.0f) * size - size * 0.5f;

        glVertex2f(px, py);

        if (i > 0) {
            float px2 = x - (sx / 12.0f) * size;
            glVertex2f(px2, py);
        }
    }
    glEnd();
}

void drawProfessionalBasket(float x, float y, float w, float h, float wobble) {
    glPushMatrix();
    glTranslatef(x + w/2, y + h/2, 0);
    glRotatef(wobble * 5, 0, 0, 1);
    glTranslatef(-(x + w/2), -(y + h/2), 0);

    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    glColor4f(0.0f, 0.0f, 0.0f, 0.3f);
    glBegin(GL_QUADS);
    glVertex2f(x + 5, y - 10);
    glVertex2f(x + w + 5, y - 10);
    glVertex2f(x + w - 5, y - 5);
    glVertex2f(x + 10, y - 5);
    glEnd();

    drawGradientRect(x, y, w, h, 0.9f, 0.7f, 0.3f, 1.0f, 0.7f, 0.5f, 0.2f, 1.0f);

    glColor4f(0.6f, 0.4f, 0.1f, 0.8f);
    glLineWidth(2);
    for (int i = 0; i < 8; i++) {
        glBegin(GL_LINES);
        glVertex2f(x + i * w / 8, y);
        glVertex2f(x + i * w / 8 + 10, y + h);
        glEnd();
    }

    glColor4f(1.0f, 0.9f, 0.6f, 0.9f);
    glLineWidth(3);
    glBegin(GL_LINE_STRIP);
    glVertex2f(x, y);
    glVertex2f(x + w, y);
    glVertex2f(x + w - 10, y + h);
    glVertex2f(x + 10, y + h);
    glVertex2f(x, y);
    glEnd();

    glDisable(GL_BLEND);
    glPopMatrix();
}

void createParticles(float x, float y, int count, float r, float g, float b) {
    if (particles.size() + count > PARTICLE_POOL_MAX) {
        size_t removeCount = (particles.size() + count) - PARTICLE_POOL_MAX;
        if (removeCount >= particles.size()) particles.clear();
        else particles.erase(particles.begin(), particles.begin() + removeCount);
    }

    for (int i = 0; i < count; i++) {
        Particle p;
        float angle = (rand() % 360) * M_PI / 180.0f;
        float speed = 50 + rand() % 100;
        p.x = x; p.y = y;
        p.vx = cos(angle) * speed;
        p.vy = sin(angle) * speed;
        p.life = p.maxLife = 0.5f + (rand() % 100) / 100.0f;
        p.size = 2 + rand() % 4;
        p.r = r; p.g = g; p.b = b; p.alpha = 1.0f;
        particles.push_back(p);
    }
}

void updateParticles(float dt) {
    for (auto &p : particles) {
        p.x += p.vx * dt; p.y += p.vy * dt;
        p.vy -= 150 * dt;
        p.life -= dt;
        p.alpha = p.life / p.maxLife;
    }
    particles.erase(remove_if(particles.begin(), particles.end(),
                    [](const Particle& p){ return p.life <= 0; }), particles.end());
}

void drawParticles() {
    if (particles.empty()) return;
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE);

    glPointSize(4.0f);
    glBegin(GL_POINTS);
    for (const auto &p : particles) {
        glColor4f(p.r, p.g, p.b, p.alpha);
        glVertex2f(p.x, p.y);
    }
    glEnd();
    glDisable(GL_BLEND);
}

void initBackgroundStars() {
    bgStars.clear();
    for (int i = 0; i < 150; i++) {
        BackgroundStar bg;
        bg.x = rand() % max(1, WINDOW_WIDTH);
        bg.y = rand() % max(1, WINDOW_HEIGHT);
        bg.size = 1.0f + (rand() % 25) / 10.0f;
        bg.twinkle = (rand() % 100) / 100.0f;
        bg.twinkleSpeed = 1.0f + (rand() % 100) / 50.0f;
        bgStars.push_back(bg);
    }
}

void initClouds() {
    clouds.clear();
    for (int i = 0; i < 5; i++) {
        Cloud c;
        c.x = rand() % max(1, WINDOW_WIDTH);
        c.y = 400 + rand() % 200;
        c.width = 100 + rand() % 150;
        c.opacity = 0.05f + (rand() % 10) / 100.0f;
        c.speed = 10 + rand() % 20;
        clouds.push_back(c);
    }
}

void startBackgroundMusic() {
    PlaySoundA("bg_2.wav", NULL, SND_FILENAME | SND_ASYNC | SND_LOOP);
}

void initGame() {
    glClearColor(colors.bg[0], colors.bg[1], colors.bg[2], 1.0f);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, WINDOW_WIDTH, 0, WINDOW_HEIGHT);
    srand(static_cast<unsigned>(time(nullptr)));

    player.width = 90; player.height = 25;
    player.x = WINDOW_WIDTH / 2 - player.width / 2;
    player.y = 60;

    player.baseSpeed = 400.0f;
    player.speed = player.baseSpeed + (currentLevel - 1) * 80.0f;

    player.movingLeft = player.movingRight = false;
    player.wobble = 0;

    initBackgroundStars();
    initClouds();

    currentLevel = 1; score = 0; starsCollected = 0; starsMissed = 0;
    gravityIncrease = 0.0f; MAX_STARS = 3; gameTime = 0;
    spawnAccumulator = 0.0f;

    particles.clear();
    stars.clear();
}

void resetLevel() {
    stars.clear();
    starsCollected = 0; starsMissed = 0;
    particles.clear();
    spawnAccumulator = 0.0f;
    player.x = WINDOW_WIDTH / 2 - player.width / 2;
    player.movingLeft = player.movingRight = false;
}

void startLevel() {
    player.speed = player.baseSpeed + (currentLevel - 1) * 80.0f;
    const float MAX_PLAYER_SPEED = 2000.0f;
    if (player.speed > MAX_PLAYER_SPEED) player.speed = MAX_PLAYER_SPEED;

    resetLevel();
    gameState = PLAYING;
}

void spawnStar() {
    if ((int)stars.size() >= MAX_STARS) return;
    Star s;
    s.x = 30 + rand() % max(1, WINDOW_WIDTH - 60);
    s.y = WINDOW_HEIGHT;
    s.speed = 60.0f + (rand() % 10) * 3.0f + gravityIncrease * 80.0f + currentLevel * 20.0f;
    s.active = true;
    s.rotation = rand() % 360;
    s.scale = 1.0f;
    s.pulse = 0;
    stars.push_back(s);
}

void updateGameLogic(float dt) {
    player.wobble = sin(gameTime * 10) * (player.movingLeft || player.movingRight ? 1.0f : 0.3f);

    if (player.movingLeft) player.x -= player.speed * dt;
    if (player.movingRight) player.x += player.speed * dt;
    player.x = max(0.0f, min(player.x, WINDOW_WIDTH - player.width));

    for (auto &s : stars) {
        if (!s.active) continue;
        s.y -= s.speed * dt;
        s.rotation += 50 * dt;
        s.pulse = sin(gameTime * 3) * 0.15f + 1.0f;

        if (s.y < player.y + player.height && s.y > player.y - 15 &&
            s.x > player.x - 15 && s.x < player.x + player.width + 15) {
            s.active = false;
            starsCollected++;
            score += 1;
            PlaySoundA("collect.wav", NULL, SND_FILENAME | SND_ASYNC);
            createParticles(s.x, s.y, 20, 1.0f, 1.0f, 0.4f);
        }

        if (s.y < -30) {
            s.active = false;
            starsMissed++;
            createParticles(s.x, 30, 10, 1.0f, 0.3f, 0.3f);
            PlaySoundA("missed_2.wav", NULL, SND_FILENAME | SND_ASYNC);

            if (starsMissed >= getMaxMisses(currentLevel)){
                gameState = GAME_OVER;
                PlaySoundA("game_over.wav", NULL, SND_FILENAME | SND_ASYNC);
            }
        }
    }

    stars.erase(remove_if(stars.begin(), stars.end(),
                [](const Star& s){ return !s.active; }), stars.end());

    if (starsCollected >= getStarsRequired(currentLevel) && gameState == PLAYING){
        gameState = LEVEL_COMPLETE;
        PlaySoundA("level_complete.wav", NULL, SND_FILENAME | SND_ASYNC);
    }

    updateParticles(dt);

    for (auto &c : clouds) {
        c.x += c.speed * dt;
        if (c.x > WINDOW_WIDTH) c.x = -c.width;
    }
}

void drawHUD() {
    float padding = 20;
    float hudHeight = 80;

    drawRoundedRect(padding, WINDOW_HEIGHT - hudHeight - padding,
                    WINDOW_WIDTH - 2*padding, hudHeight, 10,
                    0.1f, 0.1f, 0.2f, 0.8f);

    ostringstream ss;
    ss << "LEVEL " << currentLevel;
    drawTextWithShadow(ss.str().c_str(), padding + 20, WINDOW_HEIGHT - padding - 25);

    ss.str(""); ss << "SCORE: " << score;
    drawTextWithShadow(ss.str().c_str(), padding + 20, WINDOW_HEIGHT - padding - 55);

    ss.str(""); ss << "STARS: " << starsCollected << "/" << getStarsRequired(currentLevel);
    drawTextWithShadow(ss.str().c_str(), WINDOW_WIDTH - 250, WINDOW_HEIGHT - padding - 25);

    glColor3fv(colors.warning);

    int maxLives = getMaxMisses(currentLevel);
    int remainingLives = maxLives - starsMissed;

    float startX = WINDOW_WIDTH - 240;
    float y = WINDOW_HEIGHT - 70;
    float spacing = 28;

    for (int i = 0; i < remainingLives; i++) {
        drawHeart(startX + i * spacing, y, 6);
    }

    float barWidth = 200;
    float barX = WINDOW_WIDTH/2 - barWidth/2;
    float barY = WINDOW_HEIGHT - padding - 65;
    drawRoundedRect(barX, barY, barWidth, 15, 7, 0.2f, 0.2f, 0.3f, 0.9f);
    float progress = (float)starsCollected / getStarsRequired(currentLevel);
    drawRoundedRect(barX + 2, barY + 2, (barWidth - 4) * progress, 11, 5,
                    colors.accent[0], colors.accent[1], colors.accent[2], 1.0f);
}

void display() {
    glClear(GL_COLOR_BUFFER_BIT);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    for (const auto& c : clouds) {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
        glColor4f(0.15f, 0.15f, 0.25f, c.opacity);
        glBegin(GL_TRIANGLE_FAN);
        glVertex2f(c.x + c.width/2, c.y);
        for (int i = 0; i <= 20; i++) {
            float angle = i * M_PI / 20;
            glVertex2f(c.x + c.width/2 + cos(angle) * c.width/2, c.y + sin(angle) * 30);
        }
        glEnd();
        glDisable(GL_BLEND);
    }

    for (const auto& bg : bgStars) {
        float brightness = 0.6f + 0.4f * sin(gameTime * bg.twinkleSpeed + bg.twinkle * 100);
        glColor3f(brightness, brightness, brightness * 1.1f);
        glPointSize(bg.size);
        glBegin(GL_POINTS);
        glVertex2f(bg.x, bg.y);
        glEnd();
    }

    if (gameState == MENU) {
        float boxX = WINDOW_WIDTH/2 - 250;
        float boxY = WINDOW_HEIGHT/2 - 150;
        float boxW = 500;
        float boxH = 300;

        drawRoundedRect(boxX, boxY, boxW, boxH, 20, 0.1f, 0.1f, 0.2f, 0.9f);

        glColor3f(colors.accent[0], colors.accent[1], colors.accent[2]);
        drawLargeTextWithShadow("CATCH THE STAR", boxX + boxW/2 - 100, boxY + boxH - 50);

        drawEnhancedStar(boxX + boxW/2 - 180, boxY + boxH - 40, 15, gameTime * 30, 1.0f, 1.0f, 0.4f);
        drawEnhancedStar(boxX + boxW/2 + 180, boxY + boxH - 40, 15, -gameTime * 30, 1.0f, 1.0f, 0.4f);

        drawTextWithShadow("Catch falling stars with your basket!", boxX + boxW/2 - 140, boxY + boxH - 100);
        drawTextWithShadow("Limited lives – fewer as levels increase!", boxX + boxW/2 - 150, boxY + boxH - 140);

        glColor3f(colors.accent[0], colors.accent[1], colors.accent[2]);
        float pulse = 0.8f + 0.2f * sin(gameTime * 3);
        glColor3f(colors.accent[0] * pulse, colors.accent[1] * pulse, colors.accent[2] * pulse);
        drawTextWithShadow("Press SPACE to start", boxX + boxW/2 - 90, boxY + 90);

        drawTextWithShadow("Use LEFT/RIGHT arrows to move", boxX + boxW/2 - 140, boxY + 50);
    }
    else if (gameState == PLAYING) {
        drawProfessionalBasket(player.x, player.y, player.width, player.height, player.wobble);

        for (const auto &st : stars) {
            if (st.active) {
                drawEnhancedStar(st.x, st.y, 14 * st.pulse, st.rotation, 1.0f, 0.95f, 0.4f, st.pulse);
            }
        }

        drawParticles();
        drawHUD();
    }
    else if (gameState == LEVEL_COMPLETE) {
        float boxX = WINDOW_WIDTH/2 - 200;
        float boxY = WINDOW_HEIGHT/2 - 125;
        float boxW = 400;
        float boxH = 250;

        drawRoundedRect(boxX, boxY, boxW, boxH, 20, 0.1f, 0.2f, 0.1f, 0.95f);

        glColor3f(0.4f, 1.0f, 0.5f);
        drawLargeTextWithShadow("LEVEL COMPLETE!", boxX + boxW/2 - 115, boxY + boxH - 40);

        ostringstream ss;
        ss << "Score: " << score;
        drawTextWithShadow(ss.str().c_str(), boxX + boxW/2 - 45, boxY + boxH/2 + 10);

        glColor3f(colors.accent[0], colors.accent[1], colors.accent[2]);
        drawTextWithShadow("Press SPACE for next level", boxX + boxW/2 - 125, boxY + 50);
    }
    else if (gameState == GAME_OVER) {
        float boxX = WINDOW_WIDTH/2 - 200;
        float boxY = WINDOW_HEIGHT/2 - 125;
        float boxW = 400;
        float boxH = 250;

        drawRoundedRect(boxX, boxY, boxW, boxH, 20, 0.2f, 0.1f, 0.1f, 0.95f);

        glColor3f(colors.warning[0], colors.warning[1], colors.warning[2]);
        drawLargeTextWithShadow("GAME OVER", boxX + boxW/2 - 80, boxY + boxH - 40);

        ostringstream ss;
        ss << "Final Score: " << score;
        drawTextWithShadow(ss.str().c_str(), boxX + boxW/2 - 65, boxY + boxH/2 + 20);
        ss.str(""); ss << "Level Reached: " << currentLevel;
        drawTextWithShadow(ss.str().c_str(), boxX + boxW/2 - 75, boxY + boxH/2 - 20);

        glColor3f(colors.accent[0], colors.accent[1], colors.accent[2]);
        drawTextWithShadow("Press SPACE to play again", boxX + boxW/2 - 115, boxY + 50);
    }

    glutSwapBuffers();
}

void updateScene(int) {
    static int lastTime = glutGet(GLUT_ELAPSED_TIME);
    int now = glutGet(GLUT_ELAPSED_TIME);
    float dt = (now - lastTime) / 1000.0f;
    if (dt > 0.1f) dt = 0.1f;
    lastTime = now;
    gameTime += dt;

    if (gameState == PLAYING) {
        updateGameLogic(dt);

        float levelFactor = 1.0f - 0.05f * (currentLevel - 1);
        levelFactor = max(0.4f, levelFactor);

        float adjustedInterval = spawnIntervalBase * levelFactor / (1.0f + gravityIncrease * 0.5f);
        adjustedInterval *= (0.85f + (rand() % 31) / 100.0f);

        spawnAccumulator += dt;
        if ((int)stars.size() >= MAX_STARS) spawnAccumulator = min(spawnAccumulator, adjustedInterval * 0.25f);
        while (spawnAccumulator >= adjustedInterval &&  (int)stars.size() < MAX_STARS &&  starsCollected < getStarsRequired(currentLevel)) {
            spawnAccumulator -= adjustedInterval;
            spawnStar();
        }
    }

    glutPostRedisplay();
    glutTimerFunc(16, updateScene, 0);
}

void keyboard(unsigned char key, int x, int y) {
    if (key == 32) {
        if (gameState == MENU) {
            currentLevel = 1; score = 0; gravityIncrease = 0.0f; MAX_STARS = 3;
            player.baseSpeed = 400.0f;
            player.speed = player.baseSpeed + (currentLevel - 1) * 80.0f;
            startLevel();
        }
        else if (gameState == LEVEL_COMPLETE) {
            currentLevel++;
            gravityIncrease += 0.05f;
            if (MAX_STARS < MAX_STARS_CAP) MAX_STARS++;
            startLevel();
        }
        else if (gameState == GAME_OVER) {
            currentLevel = 1; score = 0; gravityIncrease = 0.0f; MAX_STARS = 3;
            player.baseSpeed = 400.0f;
            player.speed = player.baseSpeed;
            gameState = MENU;
        }
    }
    if (key == 27) {
        PlaySoundA(NULL, NULL, 0);
        exit(0);
    }
}

void specialKeys(int key, int x, int y) {
    if (gameState == PLAYING) {
        if (key == GLUT_KEY_LEFT) player.movingLeft = true;
        else if (key == GLUT_KEY_RIGHT) player.movingRight = true;
    }
}

void specialKeysUp(int key, int x, int y) {
    if (gameState == PLAYING) {
        if (key == GLUT_KEY_LEFT) player.movingLeft = false;
        else if (key == GLUT_KEY_RIGHT) player.movingRight = false;
    }
}

void reshape(int w, int h) {
    glViewport(0, 0, w, h);
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluOrtho2D(0, w, 0, h);
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();

    WINDOW_WIDTH = w;
    WINDOW_HEIGHT = h;

    initBackgroundStars();
    initClouds();
    player.y = 60;
    player.x = max(0.0f, min(player.x, w - player.width));
}

int main(int argc, char** argv) {
    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB);
    glutInitWindowSize(WINDOW_WIDTH, WINDOW_HEIGHT);
    glutCreateWindow("Catch the Star");

    initGame();
    startBackgroundMusic();

    glutDisplayFunc(display);
    glutKeyboardFunc(keyboard);
    glutSpecialFunc(specialKeys);
    glutSpecialUpFunc(specialKeysUp);
    glutReshapeFunc(reshape);
    glutTimerFunc(16, updateScene, 0);

    glutMainLoop();

    return 0;
}
