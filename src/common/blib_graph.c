// This file is part of SmallBASIC
//
// SmallBASIC RTL - GRAPHICS
//
// This program is distributed under the terms of the GPL v2.0 or later
// Download the GNU Public License (GPL) from www.gnu.org
//
// Copyright(C) 2000 Nicholas Christopoulos

#include "common/device.h"
#include "common/pproc.h"
#include "common/messages.h"
#include "include/var.h"

// graphics - relative coordinates
int gra_x;
int gra_y;

void graph_reset() {
  gra_x = gra_y = 0;
}

//
//  VIEW [x1,y1,x2,y2[,c[,b]]]
//
void cmd_view() {
  ipt_t p1, p2;
  int32_t prev_color = dev_fgcolor;
  int32_t color = dev_bgcolor;
  int32_t bcolor = -1;

  if (code_peek() != kwTYPE_EOC && code_peek() != kwTYPE_LINE) {
    p1 = par_getipt();
    if (prog_error)
      return;
    par_getcomma();
    if (prog_error)
      return;
    p2 = par_getipt();
    if (prog_error)
      return;
    if (code_peek() == kwTYPE_SEP) {
      par_getcomma();
      if (prog_error)
        return;
      color = par_getint();
      if (prog_error)
        return;
      if (code_peek() == kwTYPE_SEP) {
        par_getcomma();
        if (prog_error)
          return;
        bcolor = par_getint();
        if (prog_error)
          return;
      }
    }

    dev_setcolor(color);
    dev_rect(p1.x, p1.y, p2.x, p2.y, 1);
    if (bcolor != -1) {
      dev_setcolor(bcolor);
      dev_rect(p1.x - 1, p1.y - 1, p2.x + 1, p2.y + 1, 0);
    }
    dev_setcolor(prev_color);
    dev_viewport(p1.x, p1.y, p2.x, p2.y);
  } else {
    dev_viewport(0, 0, 0, 0);
  }
}

//
//  WINDOW [x1,y1,x2,y2]
//
void cmd_window() {
  ipt_t p1, p2;

  if (code_peek() != kwTYPE_EOC && code_peek() != kwTYPE_LINE) {
    p1 = par_getipt();
    if (prog_error)
      return;
    par_getcomma();
    if (prog_error)
      return;
    p2 = par_getipt();
    if (prog_error)
      return;
    dev_window(p1.x, p2.y, p2.x, p1.y); // QB compatible
    // dev_window(p1.x, p1.y, p2.x, p2.y); // SB default (logical one)
  } else {
    dev_window(0, 0, 0, 0);
  }
}

//
//  PSET [STEP] x, y [, color | COLOR color]
//
void cmd_pset() {
  long color = dev_fgcolor;
  int32_t step1 = 0;
  ipt_t pt;

  /*
   * [STEP] x, y
   */
  if (code_peek() == kwSTEP) {
    code_skipnext();
    step1 = 1;
  }

  pt = par_getipt();
  if (step1)
    (pt.x += gra_x, pt.y += gra_y);

  if (code_peek() == kwCOLOR) {
    code_skipnext();
    color = par_getint();
    if (prog_error)
      return;
  }
  if (code_peek() == kwTYPE_SEP) {
    par_getcomma();
    if (prog_error)
      return;
    color = par_getint();
    if (prog_error)
      return;
  }

  gra_x = pt.x;
  gra_y = pt.y;

  if (color != dev_fgcolor) {
    int prev_color = dev_fgcolor;

    dev_setcolor(color);
    dev_setpixel(pt.x, pt.y);
    dev_setcolor(prev_color);
  } else
    dev_setpixel(pt.x, pt.y);
}

//
//  LINE [STEP] x, y [{,|STEP} x2, y2] [, color | COLOR color]
//
void cmd_line() {
  ipt_t p1, p2;
  byte step = 0;
  int32_t color = dev_fgcolor;

  /*
   * [STEP] x, y
   */
  if (code_peek() == kwSTEP) {
    code_skipnext();
    step = 1;
  }

  p1 = par_getipt();
  if (step) {
    (p1.x += gra_x, p1.y += gra_y, step = 0);
  }
  if (code_peek() == kwTYPE_SEP) {
    par_getcomma();
  }
  /*
   * x, y [,] ---> [STEP] ?
   */
  if (code_peek() == kwSTEP) {
    code_skipnext();
    step = 1;
  }

  if (code_peek() != kwCOLOR && code_peek() != kwTYPE_EOC && code_peek() != kwTYPE_LINE) {
    /*
     * [STEP] x, y [[,]STEP] ---> x2, y2
     */
    p2 = par_getipt();
    if (step)
      (p2.x += p1.x, p2.y += p1.y);
  } else {
    p2 = p1;
    p1.x = gra_x;
    p1.y = gra_y;
  }

  if (code_peek() == kwTYPE_SEP) {
    par_getcomma();
    if (prog_error)
      return;
    color = par_getint();
    if (prog_error)
      return;
  }
  if (code_peek() == kwCOLOR) {
    code_skipnext();
    color = par_getint();
    if (prog_error)
      return;
  }

  /*
   * draw
   */
  gra_x = p2.x;
  gra_y = p2.y;

  if (color != dev_fgcolor) {
    int32_t prev_color = dev_fgcolor;

    dev_setcolor(color);
    dev_line(p1.x, p1.y, p2.x, p2.y);
    dev_setcolor(prev_color);
  } else
    dev_line(p1.x, p1.y, p2.x, p2.y);
}

//
//  RECT [STEP] x, y [{,|STEP} x2, y2] [COLOR color] [FILLED]
//
void cmd_rect() {
  ipt_t p1, p2;
  int32_t color = dev_fgcolor;
  byte fill = 0, step = 0;

  /*
   * [STEP] x, y
   */
  if (code_peek() == kwSTEP) {
    code_skipnext();
    step = 1;
  }

  p1 = par_getipt();
  if (step)
    (p1.x += gra_x, p1.y += gra_y, step = 0);

  if (code_peek() == kwTYPE_SEP)
    par_getcomma();

  /*
   * x, y [,] ---> [STEP] ?
   */
  if (code_peek() == kwSTEP) {
    code_skipnext();
    step = 1;
  }

  if (code_peek() != kwCOLOR && code_peek() != kwFILLED && code_peek() != kwTYPE_EOC
      && code_peek() != kwTYPE_LINE) {
    /*
     * [STEP] x, y [[,]STEP] ---> x2, y2
     */
    p2 = par_getipt();
    if (step)
      (p2.x += p1.x, p2.y += p1.y);
  } else {
    p2 = p1;
    p1.x = gra_x;
    p1.y = gra_y;
  }

  if (code_peek() == kwTYPE_SEP) {
    par_getcomma();
    if (prog_error)
      return;
    color = par_getint();
    if (prog_error)
      return;
  }
  if (code_peek() == kwCOLOR) {
    code_skipnext();
    color = par_getint();
    if (prog_error)
      return;
  }
  if (code_peek() == kwFILLED) {
    code_skipnext();
    fill = 1;
  }

  /*
   * draw
   */
  gra_x = p2.x;
  gra_y = p2.y;

  if (color != dev_fgcolor) {
    int prev_color = dev_fgcolor;

    dev_setcolor(color);
    dev_rect(p1.x, p1.y, p2.x, p2.y, fill);
    dev_setcolor(prev_color);
  } else
    dev_rect(p1.x, p1.y, p2.x, p2.y, fill);
}

//
//  DRAWPOLY v() [, xorg, yorg [, scale[, color]] [COLOR color] [FILLED]
//
//  0,2,4... x
//  1,3,5... y
//
void cmd_drawpoly() {
  int i, count;
  var_num_t xorg = 0, yorg = 0;
  int32_t prev_color = dev_fgcolor;
  int32_t color = dev_fgcolor;
  byte filled = 0, scalef = 0;
  var_num_t scale = 1.0;
  ipt_t *poly = NULL;

  // array
  count = par_getipoly(&poly);
  if (prog_error) {
    free(poly);
    return;
  }
  if (count == 0) {
    free(poly);
    return;
  }
  // x,y origin
  if (code_peek() == kwTYPE_SEP) {
    par_getcomma();
    if (!prog_error) {
      xorg = par_getreal();
      if (!prog_error) {
        par_getcomma();
        if (!prog_error)
          yorg = par_getreal();
      }
    }

    if (prog_error) {
      free(poly);
      return;
    }

    // scale factor
    if (code_peek() == kwTYPE_SEP) {
      par_getcomma();
      if (!prog_error) {
        scale = par_getnum();
        if (!prog_error) {
          scalef++;
          if (code_peek() == kwTYPE_SEP) {
            par_getcomma();
            if (!prog_error)
              color = par_getint();
          }
        }
      }
    }

    if (prog_error) {
      free(poly);
      return;
    }
  }

  // color
  if (code_peek() == kwCOLOR) {
    code_skipnext();
    color = par_getint();
    if (prog_error) {
      free(poly);
      return;
    }
  }

  // filled
  if (code_peek() == kwFILLED) {
    code_skipnext();
    filled++;
  }

  // scale it and move it
  if (scalef || xorg != 0 || yorg != 0) {
    if (scalef) {
      for (i = 0; i < count; i++) {
        poly[i].x = xorg + poly[i].x * scale;
        poly[i].y = yorg + poly[i].y * scale;
      }
    } else {
      for (i = 0; i < count; i++) {
        poly[i].x = xorg + poly[i].x;
        poly[i].y = yorg + poly[i].y;
      }
    }
  }

  // ready
  if (color != dev_fgcolor)
    dev_setcolor(color);

  if (!filled) {
    for (i = 1; i < count; i++)
      dev_line(poly[i - 1].x, poly[i - 1].y, poly[i].x, poly[i].y);
  } else
    dev_pfill(poly, count);

  // cleanup
  free(poly);

  if (color != prev_color)
    dev_setcolor(prev_color);
}

//
//  CIRCLE [STEP] x, y, r [, aspect[, color]] [COLOR color] [FILLED]
//
void cmd_circle() {
  int32_t color = dev_fgcolor;
  byte fill = 0, step = 0;
  ipt_t pt;
  int r;
  var_num_t aspect = 1.0;
  byte code;

  /*
   * [STEP] x, y
   */
  code = code_peek();
  if (code == kwSTEP) {
    code_skipnext();
    step = 1;
  }

  // xc,yc
  pt = par_getipt();
  if (prog_error)
    return;
  // r
  par_getcomma();
  if (prog_error)
    return;
  r = par_getint();
  if (prog_error)
    return;
  if (step)
    (pt.x += gra_x, pt.y += gra_y);

  // aspect
  if (code_peek() == kwTYPE_SEP) {
    par_getcomma();
    if (prog_error)
      return;
    aspect = par_getnum();
    if (prog_error)
      return;

    if (code_peek() == kwTYPE_SEP) {
      par_getcomma();
      if (prog_error)
        return;
      color = par_getint();
      if (prog_error)
        return;
    }
  }

  // COLOR
  if (code_peek() == kwCOLOR) {
    code_skipnext();
    color = par_getint();
    if (prog_error)
      return;
  }

  // FILLED
  if (code_peek() == kwFILLED) {
    code_skipnext();
    fill = 1;
  }

  if (color != dev_fgcolor) {
    int32_t prev_color = dev_fgcolor;

    dev_setcolor(color);
    dev_ellipse(pt.x, pt.y, r, r, aspect, fill);
    dev_setcolor(prev_color);
  } else
    dev_ellipse(pt.x, pt.y, r, r, aspect, fill);
}

//
//  ARC [STEP] x, y, r, start, end [, aspect[, color]] [COLOR color]
//
void cmd_arc() {
  int32_t color = dev_fgcolor;
  byte step = 0;
  int r;
  var_num_t as, ae, aspect = 1.0;
  byte code;
  ipt_t pt;

  /*
   * [STEP] x, y
   */
  code = code_peek();
  if (code == kwSTEP) {
    code_skipnext();
    step = 1;
  }

  // xc,yc
  pt = par_getipt();
  if (prog_error)
    return;

  // r
  par_getcomma();
  if (prog_error)
    return;
  r = par_getint();
  if (prog_error)
    return;

  // a.st.
  par_getcomma();
  if (prog_error)
    return;
  as = par_getnum();
  if (prog_error)
    return;

  // a.end
  par_getcomma();
  if (prog_error)
    return;
  ae = par_getnum();
  if (prog_error)
    return;

  if (step)
    (pt.x += gra_x, pt.y += gra_y);

  // aspect
  if (code_peek() == kwTYPE_SEP) {
    par_getcomma();
    if (prog_error)
      return;
    aspect = par_getnum();
    if (prog_error)
      return;

    if (code_peek() == kwTYPE_SEP) {
      par_getcomma();
      if (prog_error)
        return;
      color = par_getint();
      if (prog_error)
        return;
    }
  }

  if (code_peek() == kwCOLOR) {
    code_skipnext();
    color = par_getint();
    if (prog_error)
      return;
  }

  if (color != dev_fgcolor) {
    int32_t prev_color = dev_fgcolor;

    dev_setcolor(color);
    dev_arc(pt.x, pt.y, r, as, ae, aspect);
    dev_setcolor(prev_color);
  } else {
    dev_arc(pt.x, pt.y, r, as, ae, aspect);
  }
}

//
//  PAINT [STEP] x, y [, fillcolor [, bordercolor]]
//
void cmd_paint() {
  int32_t prev_color = dev_fgcolor;
  int32_t color = dev_fgcolor;
  byte step = 0;
  int32_t fc = dev_fgcolor, bc = -1;
  byte code;
  ipt_t pt;

  /*
   * [STEP] x, y
   */
  code = code_peek();
  if (code == kwSTEP) {
    code_skipnext();
    step = 1;
  }

  // xc,yc
  pt = par_getipt();
  if (prog_error) {
    return;
  }
  if (step) {
    (pt.x += gra_x, pt.y += gra_y);
  }
  // fillcolor
  if (code_peek() == kwTYPE_SEP) {
    par_getcomma();
    if (prog_error) {
      return;
    }
    fc = par_getint();
    if (prog_error) {
      return;
    }
  }

  // bordercolor
  if (code_peek() == kwTYPE_SEP) {
    par_getcomma();
    if (prog_error) {
      return;
    }
    bc = par_getint();
    if (prog_error) {
      return;
    }
  }

  dev_setcolor(color);
  dev_ffill(pt.x, pt.y, fc, bc);
  dev_setcolor(prev_color);
}

//
char *draw_getval(const char *src, int *c) {
  char *p = (char *) src;
  char *dst, buf[64];

  dst = buf;
  p++;
  *c = 0;
  if (*p == '-') {
    *dst = '-';
    dst++;
    p++;
  }

  while (is_digit(*p)) {
    *dst++ = *p++;
  }
  *dst = '\0';

  *c = xstrtol(buf);
  return p;
}

//
//  DRAW "commands"
//
void cmd_draw() {
  register int draw = 1, update = 1;
  int x, y, r;
  int32_t prev_color = dev_fgcolor;
  char *p;
  var_t var;

  par_getstr(&var);
  if (prog_error) {
    return;
  }
  p = var.v.p.ptr;
  while (*p) {

    // 'N' command must affect only the next drawing command.
    update = 1;
    // Haraszti -- 'B' command must affect only the next drawing command.
    draw = 1;

    // commands prefix
    while (strchr("BbNn", *p)) {
      if (*p == 'B' || *p == 'b') { // do not draw
        draw = 0;
        p++;
      } else {
        draw = 1;
      }
      if (*p == 'N' || *p == 'n') { // do not update the position
        update = 0;
        p++;
      } else {
        update = 1;
      }
    }

    // commands
    switch (*p) {
    case 'U':
    case 'u':                  // up
      p = draw_getval(p, &y);
      if (draw) {
        dev_line(gra_x, gra_y, gra_x, gra_y - y);
      }
      if (update) {
        gra_y -= y;
      }
      continue;
    case 'D':
    case 'd':                  // down
      p = draw_getval(p, &y);
      if (draw) {
        dev_line(gra_x, gra_y, gra_x, gra_y + y);
      }
      if (update) {
        gra_y += y;
      }
      continue;
    case 'L':
    case 'l':                  // left
      p = draw_getval(p, &x);
      if (draw) {
        dev_line(gra_x, gra_y, gra_x - x, gra_y);
      }
      if (update) {
        gra_x -= x;
      }
      continue;
    case 'R':
    case 'r':                  // right
      p = draw_getval(p, &x);
      if (draw) {
        dev_line(gra_x, gra_y, gra_x + x, gra_y);
      }
      if (update) {
        gra_x += x;
      }
      continue;
    case 'E':
    case 'e':                  // up & right
      p = draw_getval(p, &x);
      if (draw) {
        dev_line(gra_x, gra_y, gra_x + x, gra_y - x);
      }
      if (update) {
        gra_x += x;
        gra_y -= x;
      }
      continue;
    case 'F':
    case 'f':                  // down & right
      p = draw_getval(p, &x);
      if (draw) {
        dev_line(gra_x, gra_y, gra_x + x, gra_y + x);
      }
      if (update) {
        gra_x += x;
        gra_y += x;
      }
      continue;
    case 'G':
    case 'g':                  // down & left
      p = draw_getval(p, &x);
      if (draw) {
        dev_line(gra_x, gra_y, gra_x - x, gra_y + x);
      }
      if (update) {
        gra_x -= x;
        gra_y += x;
      }
      continue;
    case 'H':
    case 'h':                  // up & left
      p = draw_getval(p, &x);
      if (draw) {
        dev_line(gra_x, gra_y, gra_x - x, gra_y - x);
      }
      if (update) {
        gra_x -= x;
        gra_y -= x;
      }
      continue;
    case 'M':
    case 'm':                  // move to x, y
      if (*(p + 1) == '-') {    // relative
        r = -1;
        p++;
      }
      if (*(p + 1) == '+') {    // relative
        r = 1;
        p++;
      } else {
        r = 0;                  // absolute
      }
      p = draw_getval(p, &x);
      if (*p != ',') {
        rt_raise(ERR_DRAW_SEP);
        v_free(&var);
        return;
      } else {
        // Haraszti -- next pointer forward is an error because draw_getval
        // contain p++ too!!!
        // p ++;
      }
      p = draw_getval(p, &y);

      if (r) {
        if (draw)
          dev_line(gra_x, gra_y, gra_x + x * r, gra_y + y * r);
        if (update) {
          gra_x += x * r;
          gra_y += x * r;
        }
      } else {
        if (draw) {
          dev_line(gra_x, gra_y, x, y);
        }
        if (update) {
          gra_x = x;
          gra_y = y;
        }
      }
      continue;
    case 'C':
    case 'c':                  // color
      p = draw_getval(p, &x);
      dev_setcolor(x);
      continue;
      // Haraszti -- next case filter out the spaces or tabs and semicolons
      // (GWBASIC compatibility)
    case ' ':
    case '\t':
    case ';':
      p++;
      continue;
    default:
      rt_raise(ERR_DRAW_CMD, *p);
      v_free(&var);
      return;
    }
    p++;
  }

  dev_setcolor(prev_color);
  v_free(&var);
}

var_t *par_getm3() {
  // array
  var_t *vp = par_getvarray();
  if (prog_error) {
    return NULL;
  }
  if (vp == NULL || vp->type != V_ARRAY || v_asize(vp) != 9) {
    err_typemismatch();
    return NULL;
  }
  return vp;
}

void m3combine(var_t *m, var_num_t nm[3][3]) {
  var_num_t om[3][3];

  // copy m to om
  for (int i = 0; i < 3; i++) {
    for (int j = 0; j < 3; j++) {
      var_t *e = v_elem(m, (i * 3 + j));
      if (e->type == V_NUM) {
        om[i][j] = e->v.n;
      } else if (e->type == V_INT) {
        om[i][j] = e->v.i;
      } else {
        om[i][j] = v_getval(e);
      }
    }
  }

  // combine
  for (int i = 0; i < 3; i++) {
    for (int j = 0; j < 3; j++) {
      var_t *e = v_elem(m, (i * 3 + j));
      if (e->type != V_NUM) {
        v_free(e);
      }
      e->type = V_NUM;
      e->v.n = nm[i][0] * om[0][j] + nm[i][1] * om[1][j] + nm[i][2] * om[2][j];
    }
  }
}

void m3ident(var_num_t m[3][3]) {
  for (int i = 0; i < 3; i++) {
    for (int j = 0; j < 3; j++) {
      m[i][j] = (i == j) ? 1.0 : 0.0;
    }
  }
}

//
//  M3IDENT BYREF m3x3
//
void cmd_m3ident() {
  var_t *m = par_getm3(); IF_PROG_ERR_RTN;
  for (int i = 0; i < 3; i++) {
    for (int j = 0; j < 3; j++) {
      var_t *e = v_elem(m, (i * 3 + j));
      v_init(e);
      e->type = V_NUM;
      e->v.n = (i == j) ? 1.0 : 0.0;
    }
  }
}

//
//  M3ROTATE BYREF m3x3, angle[, x, y]
//
void cmd_m3rotate() {
  var_t *m;
  var_num_t angle, x = 0, y = 0, c, s;
  var_num_t matrix[3][3];

  m = par_getm3(); IF_PROG_ERR_RTN;
  par_getcomma();  IF_PROG_ERR_RTN;
  angle = par_getnum(); IF_PROG_ERR_RTN;

  if (code_peek() == kwTYPE_SEP) {
    par_getcomma();   IF_PROG_ERR_RTN;
    x = par_getnum(); IF_PROG_ERR_RTN;
    par_getcomma();   IF_PROG_ERR_RTN;
    y = par_getnum(); IF_PROG_ERR_RTN;
  }

  c = cos(angle);
  s = sin(angle);

  m3ident(matrix);
  matrix[0][0] = c;
  matrix[0][1] = s;
  matrix[1][0] = -s;
  matrix[1][1] = c;
  matrix[2][0] = (1.0 - c) * x + (s * y);
  matrix[2][1] = (1.0 - c) * y - (s * x);
  m3combine(m, matrix);
}

//
//  M3SCALE BYREF m3x3, x, y, fx, fy
//
void cmd_m3scale() {
  var_t *m;
  var_num_t x, y, fx, fy;
  var_num_t matrix[3][3];

  m = par_getm3();  IF_PROG_ERR_RTN;
  par_getcomma();   IF_PROG_ERR_RTN;
  x = par_getnum(); IF_PROG_ERR_RTN;
  par_getcomma();   IF_PROG_ERR_RTN;
  y = par_getnum(); IF_PROG_ERR_RTN;
  par_getcomma();   IF_PROG_ERR_RTN;
  fx = par_getnum();IF_PROG_ERR_RTN;
  par_getcomma();   IF_PROG_ERR_RTN;
  fy = par_getnum();IF_PROG_ERR_RTN;

  m3ident(matrix);
  matrix[0][0] = fx;
  matrix[1][1] = fy;
  matrix[2][0] = (1.0 - fx) * x;
  matrix[2][1] = (1.0 - fy) * y;
  m3combine(m, matrix);
}

//
//  M3TRANS BYREF m3x3, x, y
//
void cmd_m3translate() {
  var_t *m;
  var_num_t x, y;
  var_num_t matrix[3][3];

  m = par_getm3();  IF_PROG_ERR_RTN;
  par_getcomma();   IF_PROG_ERR_RTN;
  x = par_getnum(); IF_PROG_ERR_RTN;
  par_getcomma();   IF_PROG_ERR_RTN;
  y = par_getnum(); IF_PROG_ERR_RTN;

  m3ident(matrix);
  matrix[2][0] = x;
  matrix[2][1] = y;
  m3combine(m, matrix);
}

//
//  M3APPLY m3x3, BYREF poly
//
void cmd_m3apply() {
  var_t *m, *p, *e;
  var_num_t om[3][3], x, y;

  m = par_getm3();     IF_PROG_ERR_RTN;
  par_getcomma();      IF_PROG_ERR_RTN;
  p = par_getvarray(); IF_PROG_ERR_RTN;

  if (!p || p->type != V_ARRAY) {
    err_varisnotarray();
    return;
  }

  int count = v_asize(p);

  // copy m to om
  for (int i = 0; i < 3; i++) {
    for (int j = 0; j < 3; j++) {
      e = v_elem(m, i * 3 + j);
      om[i][j] = v_getreal(e);
    }
  }

  // apply
  e = v_elem(p, 0);
  if (e->type != V_ARRAY) {
    int o;

    count = (v_asize(p) >> 1);
    for (int i = 0; i < count; i++) {
      o = i << 1;
      x = v_getreal(v_elem(p, o));
      y = v_getreal(v_elem(p, o + 1));
      v_setreal(v_elem(p, o), x * om[0][0] + y * om[1][0] + om[2][0]);
      v_setreal(v_elem(p, o + 1), x * om[0][1] + y * om[1][1] + om[2][1]);
    }
  } else {
    for (int i = 0; i < count; i++) {
      e = v_elem(p, i);

      if (e->type != V_ARRAY) {
        err_parsepoly(i, 10);
      } else if ((v_asize(e) % 2) != 0) {
        err_parsepoly(i, 11);
      }
      IF_PROG_ERR_RTN;

      x = v_getreal(v_elem(e, 0));
      y = v_getreal(v_elem(e, 1));
      v_setreal(v_elem(e, 0), x * om[0][0] + y * om[1][0] + om[2][0]);
      v_setreal(v_elem(e, 1), x * om[0][1] + y * om[1][1] + om[2][1]);
    }
  }
}

//
// INTERSECT a.x, a.y, b.x, b.y, c.x, c.y, d.x, d.y, BYREF type, BYREF r.x, BYREF r.y
//
void cmd_intersect() {
  var_num_t a, b, c, s;
  pt_t A, B, C, D, R;
  var_t *type, *vrx, *vry = NULL;
  byte style = 0;

  // parameters
  A = par_getpt();
  if (prog_error)
    return;
  par_getcomma();
  if (prog_error)
    return;
  B = par_getpt();
  if (prog_error)
    return;
  par_getcomma();
  if (prog_error)
    return;
  C = par_getpt();
  if (prog_error)
    return;
  par_getcomma();
  if (prog_error)
    return;
  D = par_getpt();
  if (prog_error)
    return;
  par_getcomma();
  if (prog_error)
    return;

  type = par_getvar_ptr();
  if (prog_error)
    return;
  par_getcomma();
  if (prog_error)
    return;

  vrx = par_getvar_ptr();
  if (prog_error)
    return;
  if (code_peek() == kwTYPE_SEP) {
    par_getcomma();
    if (prog_error)
      return;
    vry = par_getvar_ptr();
    if (prog_error)
      return;
  } else
    style = 1;

  // initialize vars
  v_free(type);
  R.x = R.y = 0;

  //
  a = (B.y - A.y) * (D.x - C.x) - (B.x - A.x) * (D.y - C.y);
  b = (A.x - C.x) * (D.y - C.y) - (A.y - C.y) * (D.x - C.x);
  c = (A.x - C.x) * (B.y - A.y) - (A.y - C.y) * (B.x - A.x);

  if (a == 0.0)
    type->v.i = (b == 0.0) ? 3 : 2;
  else {
    if (a > 0.0) {
      if ((b >= 0.0 && b <= a) && (c >= 0.0 && c <= a)) {
        type->v.i = 1;
      } else {
        type->v.i = 0;
      }
    } else {
      if ((b <= 0.0 && b >= a) && (c <= 0.0 && c >= a)) {
        type->v.i = 1;
      } else {
        type->v.i = 0;
      }
    }
  }

  //
  if (type->v.i == 1 || type->v.i == 0) {

    if (b == a || c == a || c == 0.0)
      if (type->v.i == 1)
        type->v.i = 4;          // Special case

    s = b / a;

    if (C.x == D.x)
      R.x = C.x;
    else
      R.x = A.x + ((B.x - A.x) * s);

    if (C.y == D.y)
      R.y = C.y;
    else
      R.y = A.y + ((B.y - A.y) * s);
  }

  //
  if (style == 1) {
    v_toarray1(vrx, 2);
    v_setreal(v_elem(vrx, 0), R.x);
    v_setreal(v_elem(vrx, 1), R.y);
  } else {
    v_setreal(vrx, R.x);
    v_setreal(vry, R.y);
  }
}

//
//  POLYEXT poly, BYREF xmin, BYREF ymin, BYREF xmax, BYREF ymax
//
void cmd_polyext() {
  var_t *xmin, *ymin, *xmax, *ymax;
  int count, i;
  pt_t *poly = NULL;

  count = par_getpoly(&poly);
  if (prog_error)
    return;

  par_massget("PPPP", &xmin, &ymin, &xmax, &ymax);
  if (prog_error) {
    free(poly);
    return;
  }

  // initialize vars
  v_free(xmin);
  xmin->type = V_NUM;
  v_free(xmax);
  xmax->type = V_NUM;
  v_free(ymin);
  ymin->type = V_NUM;
  v_free(ymax);
  ymax->type = V_NUM;

  if (count == 0) {
    xmin->v.n = ymin->v.n = xmax->v.n = ymax->v.n = 0.0;
    free(poly);
    return;
  }

  xmin->v.n = xmax->v.n = poly[0].x;
  ymin->v.n = ymax->v.n = poly[0].y;
  for (i = 1; i < count; i++) {
    if (poly[i].x > xmax->v.n)
      xmax->v.n = poly[i].x;
    if (poly[i].x < xmin->v.n)
      xmin->v.n = poly[i].x;

    if (poly[i].y > ymax->v.n)
      ymax->v.n = poly[i].y;
    if (poly[i].y < ymin->v.n)
      ymin->v.n = poly[i].y;
  }

  free(poly);
}
