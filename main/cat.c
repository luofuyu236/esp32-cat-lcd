/*
 * cat.c - 电子小猫：使用开源像素精灵，带触摸交互与粒子特效
 *
 * 交互设计：
 *  - 按键(GPIO4)   : 循环切换小猫配色（橘/灰/深灰/奶油白）
 *  - 摸头          : 飘爱心
 *  - 摸肚子        : 飘 ZZZ
 *  - 空闲时        : 轻微呼吸、偶尔冒泡 "MEOW!"
 *
 * 小猫身体 = cat_sprite.h 里的开源像素精灵（24x24 正面坐姿）
 */
#include "cat.h"
#include "gfx.h"
#include "hw_config.h"
#include <stdio.h>
#include "cat_user_sprites.h"
#include <math.h>
#include "esp_timer.h"
#include "esp_random.h"

/* ---------------- 配色 ---------------- */
#define C_BODY      RGB565(250, 188, 108)   /* 奶油橘身体 */
#define C_BODY_L    RGB565(255, 244, 226)   /* 浅色肚皮/脸 */
#define C_PATCH     RGB565(250, 168, 84)    /* 橘色点缀（耳朵/尾巴） */
#define C_OUTLINE   RGB565(108, 74, 60)     /* 深棕描边 */
#define C_EAR_IN    RGB565(255, 178, 190)   /* 粉内耳 */
#define C_NOSE      RGB565(250, 130, 150)
#define C_EYE       RGB565(72, 48, 40)
#define C_BLUSH     RGB565(255, 178, 190)
#define C_WISKER    RGB565(182, 150, 128)
#define C_BELL      RGB565(255, 208, 90)
#define C_TONGUE    RGB565(255, 140, 160)
#define C_MOUTH     RGB565(110, 60, 50)

#define C_BG_TOP    RGB565(178, 222, 255)
#define C_BG_BOT    RGB565(236, 248, 255)
#define C_GRASS     RGB565(122, 202, 122)
#define C_SHADOW    RGB565(166, 198, 166)
#define C_INFO_TXT  RGB565(80, 80, 100)

/* ---------------- 状态 ---------------- */
static cat_expr_t s_base_expr = CAT_EXPR_IDLE;
static cat_expr_t s_transient_expr = CAT_EXPR_IDLE;
static uint32_t   s_transient_until = 0;
static bool       s_transient_active = false;

static uint32_t s_bubble_until = 0;    /* 下次冒泡时间 */
static uint32_t s_bubble_start = 0;    /* 本次冒泡开始 */

/* 按键：切换小猫状态（图片） */
static int s_state_idx = 0;

/* ---------------- 粒子 ---------------- */
typedef enum { PT_HEART, PT_ZZZ, PT_NOTE, PT_STAR } pt_type_t;

typedef struct {
    bool      active;
    pt_type_t type;
    int       x, y;
    int       vx, vy;
    int       life, maxlife;
    uint16_t  color;
} particle_t;

#define MAX_PARTICLES 16
static particle_t s_pt[MAX_PARTICLES];

static uint32_t s_last_spawn = 0;   /* 粒子生成节流 */

/* ---------------- 工具 ---------------- */
static int rnd(int lo, int hi) { return lo + (int)(esp_random() % (unsigned)(hi - lo + 1)); }

static cat_expr_t effective_expr(uint32_t now)
{
    if (s_transient_active && now < s_transient_until) return s_transient_expr;
    return s_base_expr;
}

/* ---------------- 粒子 ---------------- */
static void spawn_particle(pt_type_t t, int x, int y)
{
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (!s_pt[i].active) {
            s_pt[i].active = true;
            s_pt[i].type = t;
            s_pt[i].x = x;
            s_pt[i].y = y;
            s_pt[i].maxlife = rnd(1200, 2200);
            s_pt[i].life = s_pt[i].maxlife;
            switch (t) {
                case PT_HEART: s_pt[i].vx = rnd(-1, 1);  s_pt[i].vy = rnd(-3, -1); s_pt[i].color = RGB565(255, 96, 130); break;
                case PT_ZZZ:   s_pt[i].vx = rnd(1, 2);   s_pt[i].vy = -1;          s_pt[i].color = RGB565(120, 140, 195); break;
                case PT_NOTE:  s_pt[i].vx = rnd(-1, 1);  s_pt[i].vy = rnd(-3, -2); s_pt[i].color = RGB565(255, 200, 90);  break;
                case PT_STAR:  s_pt[i].vx = rnd(-1, 1);  s_pt[i].vy = rnd(-3, -1); s_pt[i].color = RGB565(255, 240, 130); break;
            }
            return;
        }
    }
}

static void update_particles(int dt)
{
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (!s_pt[i].active) continue;
        s_pt[i].life -= dt;
        if (s_pt[i].life <= 0) { s_pt[i].active = false; continue; }
        s_pt[i].x += s_pt[i].vx;
        s_pt[i].y += s_pt[i].vy;
        s_pt[i].x += (int)(sinf((float)(s_pt[i].maxlife - s_pt[i].life) * 0.03f));
    }
}

static void draw_heart(int cx, int cy, int s, uint16_t c)
{
    gfx_fill_circle(cx - s, cy - s, s, c);
    gfx_fill_circle(cx + s, cy - s, s, c);
    gfx_fill_triangle(cx - 2 * s, cy, cx + 2 * s, cy, cx, cy + 2 * s, c);
}

static void draw_z(int cx, int cy, int s, uint16_t c)
{
    gfx_draw_line(cx - s, cy - s, cx + s, cy - s, 2, c);
    gfx_draw_line(cx + s, cy - s, cx, cy, 2, c);
    gfx_draw_line(cx - s, cy, cx + s, cy, 2, c);
}

static void draw_note(int cx, int cy, int s, uint16_t c)
{
    gfx_fill_circle(cx - s, cy, s, c);
    gfx_fill_rect(cx - s, cy - 2 * s, 2, 2 * s, c);
    gfx_fill_rect(cx - s, cy - 2 * s, 2 * s, 2, c);
}

static void draw_star(int cx, int cy, int s, uint16_t c)
{
    gfx_fill_triangle(cx, cy - 2 * s, cx - s, cy, cx + s, cy, c);
    gfx_fill_triangle(cx, cy + 2 * s, cx - s, cy, cx + s, cy, c);
}

static void draw_particles(void)
{
    for (int i = 0; i < MAX_PARTICLES; i++) {
        if (!s_pt[i].active) continue;
        int s = 3 + (s_pt[i].maxlife - s_pt[i].life) / 400;
        if (s < 2) s = 2;
        switch (s_pt[i].type) {
            case PT_HEART: draw_heart(s_pt[i].x, s_pt[i].y, s, s_pt[i].color); break;
            case PT_ZZZ:   draw_z(s_pt[i].x, s_pt[i].y, s, s_pt[i].color);     break;
            case PT_NOTE:  draw_note(s_pt[i].x, s_pt[i].y, s, s_pt[i].color);  break;
            case PT_STAR:  draw_star(s_pt[i].x, s_pt[i].y, s, s_pt[i].color);  break;
        }
    }
}

/* ---------------- 气泡 ---------------- */
static void draw_bubble(const char *s)
{
    int w = gfx_text_width(s, 1) + 16;
    int bx = 120 - w / 2, by = 30;
    gfx_fill_round_rect(bx - 1, by - 1, w + 2, 22, 7, RGB565(150, 150, 170));
    gfx_fill_round_rect(bx, by, w, 20, 6, CLR_WHITE);
    gfx_fill_triangle(112, by + 20, 128, by + 20, 120, by + 30, CLR_WHITE);
    gfx_text_center(120, by + 6, s, 1, C_INFO_TXT);
}

/* ---------------- 触摸交互 ---------------- */
static bool in_head(int x, int y)
{
    float ex = (x - 120) / 45.0f;
    float ey = (y - 172) / 30.0f;
    return (ex * ex + ey * ey) <= 1.0f;
}

static bool in_body(int x, int y)
{
    if (y < 200) return false;
    float ex = (x - 120) / 47.0f;
    float ey = (y - 226) / 26.0f;
    return (ex * ex + ey * ey) <= 1.0f;
}

void cat_on_touch(int x, int y, bool pressed)
{
    if (!pressed) return;

    uint32_t now = (uint32_t)(esp_timer_get_time() / 1000);
    if (in_head(x, y)) {
        s_transient_expr = CAT_EXPR_HAPPY;
        s_transient_until = now + 2200;
        s_transient_active = true;
        if (now - s_last_spawn > 300) {
            s_last_spawn = now;
            spawn_particle(PT_HEART, rnd(96, 144), rnd(80, 100));
        }
    } else if (in_body(x, y)) {
        s_transient_expr = CAT_EXPR_SLEEPY;
        s_transient_until = now + 2800;
        s_transient_active = true;
        if (now - s_last_spawn > 300) {
            s_last_spawn = now;
            spawn_particle(PT_ZZZ, rnd(150, 170), rnd(90, 110));
        }
    }
    /* 其它区域：无动作 */
}

/* ---------------- 公开 API ---------------- */
void cat_init(void)
{
    s_base_expr = CAT_EXPR_IDLE;
    s_transient_active = false;
    for (int i = 0; i < MAX_PARTICLES; i++) s_pt[i].active = false;
    s_bubble_until = 0;
}

void cat_set_base_expr(cat_expr_t e)
{
    s_base_expr = e;
    s_transient_active = false;
}

void cat_next_expr(void)
{
    /* 按键：切换小猫状态（图片） */
    s_state_idx = (s_state_idx + 1) % CAT_STATE_COUNT;
    s_transient_active = false;
    spawn_particle(PT_STAR, 96, 80);
    spawn_particle(PT_STAR, 144, 76);
}

/* ---------------- 渲染 ---------------- */
void cat_render(uint32_t now)
{
    /* 1. 背景（纯白） */
    gfx_clear(CLR_WHITE);

    float t = now / 1000.0f;
    int breath = (int)(sinf(t * 2.0f) * 1.5f);

    cat_expr_t eff = effective_expr(now);

    /* 3. 当前状态的小猫：GIF 状态自动播放动画帧，倍率取该状态配置的 scale */
    const cat_state_t *st = &cat_states[s_state_idx];
    int frame = (st->nframes > 1) ? (now / 150) % st->nframes : 0;
    const cat_frame_t *fr = &st->frames[frame];
    int sc = st->scale;
    int sx = (LCD_H_RES - fr->w * sc) / 2;
    int sy = (LCD_V_RES - fr->h * sc) / 2 + breath;
    gfx_draw_rgb_sprite(sx, sy, sc, fr->w, fr->h, fr->pixels);

    /* 8. 粒子 */
    update_particles(16);
    draw_particles();

    /* 9. 气泡（空闲时偶尔 MEOW!） */
    if (eff == CAT_EXPR_IDLE) {
        if (now > s_bubble_until) {
            s_bubble_start = now;
            s_bubble_until = now + (uint32_t)rnd(4000, 10000);
        }
        if (now - s_bubble_start < 1500) {
            draw_bubble("MEOW!");
        }
    }

    /* 10. 顶部信息栏 */
    gfx_fill_round_rect(5, 5, 110, 20, 6, CLR_WHITE);
    char stbuf[32];
    snprintf(stbuf, sizeof(stbuf), "IMG %d/%d", s_state_idx + 1, (int)CAT_STATE_COUNT);
    gfx_text(11, 8, stbuf, 1, C_INFO_TXT);
    gfx_text(150, 8, "BOOT:NEXT", 1, RGB565(140, 160, 200));
    gfx_text_center(120, 306, "TOUCH ME!", 1, RGB565(90, 120, 90));
}
