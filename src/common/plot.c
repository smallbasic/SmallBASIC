// This file is part of SmallBASIC
//
// plot routines
//
// This program is distributed under the terms of the GPL v2.0 or later
// Download the GNU Public License (GPL) from www.gnu.org
//
// Copyright(C) 2000 Nicholas Christopoulos

#include "common/sys.h"
#include "common/var.h"
#include "common/pproc.h"
#include "common/device.h"
#include "common/blib.h"
#include "include/var.h"

struct ChartOptions {
  int type;
  int style;
  int fgColor;
  int bgColor;
  int lineColor;
  int markerColor;
  int gridColor;
  var_num_t xmin;
  var_num_t xmax;
  var_num_t ymin;
  var_num_t ymax;
  int showGrid;
  int markerSize;
  int count;
};

void cmd_chart_fstr(var_num_t v, char *buf) {
  if (fabsl(v) >= 10E+9) {
    ftostr(v / 1E+9, buf);
    if (buf[3] == '.') {
      buf[3] = '\0';
    } else {
      buf[4] = '\0';
    }
    strcat(buf, "G");
  } else if (fabsl(v) >= 10E+6) {
    ftostr(v / 1E+6, buf);
    if (buf[3] == '.') {
      buf[3] = '\0';
    } else {
      buf[4] = '\0';
    }
    strcat(buf, "M");
  } else if (fabsl(v) >= 10E+3) {
    ftostr(v / 1E+3, buf);
    if (buf[3] == '.') {
      buf[3] = '\0';
    } else {
      buf[4] = '\0';
    }
    strcat(buf, "K");
  } else {
    ftostr(v, buf);
    buf[5] = '\0';
  }
}

/*
 * draw a chart
 *
 * x1,y1-x2,y2 : the area to draw
 * yvals       : y-values
 * ycount      : number of the y-values
 * xvals       : x-values, use NULL for default 1 to ycount values
 * xcount      : number of x-values (use NULL for default)
 * opt         : plot options
 *                 type  -> 1 = line plot, 2 = bar chart, 5 = point plot
 *                 style -> bitmask:
 *                          0b000 = line only
 *                          0b001 = line + marks + values
 *                          0b010 = line                  + axis
 *                          0b100 = line + marks
 *                 xmin,xmax -> if identical then set both values according to min and max of x-values
 *                 ymin,ymax -> if identical then set both values according to min and max of y-values
 */
void chart_draw(int x1, int y1, int x2, int y2, var_num_t *yvals, int ycount,
                var_num_t *xvals, int xcount, struct ChartOptions *opt) {
  int *pts = (int *) malloc(sizeof(int) * ycount * 2);
  int textHeight = dev_textheight("0");
  int textWidth5 = dev_textwidth("00000");
  int textWidth1 = dev_textwidth("0");
  int drawOffsetX = x1 + textWidth5 + textWidth1;
  int drawOffsetY = y1 + textHeight/2;
  int drawWidth = x2 - drawOffsetX;
  int drawHeight = y2 - drawOffsetY - 3*textWidth1;
  int barWidth2 = 0;
  var_num_t ymin, ymax, xmin = 1 , xmax = ycount;
  char buf[32];
  int32_t color = dev_fgcolor;

  // limits of y values
  if (opt->ymin == opt->ymax) {
    ymin = yvals[0];
    ymax = yvals[0];
    for (int ii = 1; ii < ycount; ii++) {
      ymin = fmin(ymin, yvals[ii]);
      ymax = fmax(ymax, yvals[ii]);
    }
  }
  else {
    ymin = fmin(opt->ymin, opt->ymax);
    ymax = fmax(opt->ymin, opt->ymax);
  }

  // limits of x values if xvals is set
  if (opt->xmin == opt->xmax) {
    if (xvals) {
      xmin = xvals[0];
      xmax = xvals[0];
      for (int ii = 1; ii < xcount; ii++) {
        xmin = fmin(xmin, xvals[ii]);
        xmax = fmax(xmax, xvals[ii]);
      }
    }
  } else {
    xmin = fmin(opt->xmin, opt->xmax);
    xmax = fmax(opt->xmin, opt->xmax);
  }

  // bar chart needs different limits
  if (opt->type == 2) {
    xmin = xmin - 0.5;
    xmax = xmax + 0.5;
    ymin = 0;
  }

  // generate points
  if (ycount == xcount) {
    for (int ii = 0; ii < ycount; ii++) {
      pts[ii * 2] = drawOffsetX + drawWidth * (xvals[ii] - xmin) / (xmax - xmin);
      pts[ii * 2 + 1] = drawOffsetY + drawHeight - drawHeight * (yvals[ii] - ymin) / (ymax - ymin);
    }
  } else {
    for (int ii = 0; ii < ycount; ii++) {
      pts[ii * 2] = drawOffsetX + drawWidth * ((ii + 1) - xmin) / (xmax - xmin);
      pts[ii * 2 + 1] = drawOffsetY + drawHeight - drawHeight * (yvals[ii] - ymin) / (ymax - ymin);
    }
  }

  if (opt->style & 0x02) {
    // draw axis with labels

    dev_settextcolor(opt->fgColor, opt->bgColor);

    // y-axis: calculate spacing between ticks which leads to a "nice" labeling
    var_num_t nTicks = (var_num_t)drawHeight / (textHeight*4.0);
    var_num_t stepSize = (ymax - ymin) / nTicks;
    var_num_t exponent = floor(log10(stepSize));
    var_num_t fraction = stepSize / pow(10.0, exponent);
    var_num_t axisStart, axisEnd;

    if (fraction <= 1) {
      fraction = 1;
    } else if (fraction <= 2) {
      fraction = 2;
    } else if (fraction <= 5) {
      fraction = 5;
    } else {
      fraction = 10;
    }
    stepSize = fraction * pow(10, exponent);
    axisStart = floor(ymin/stepSize) * stepSize;
    axisEnd = ceil(ymax/stepSize) * stepSize;
    if (axisStart < ymin) {
      axisStart = axisStart + stepSize;
    }
    if (axisEnd > ymax) {
      axisEnd = axisEnd - stepSize;
    }

    // draw y axis ticks, labels and grid
    for (var_num_t yy = axisStart; yy < axisEnd + stepSize; yy += stepSize) {
      int tickPosition = drawOffsetY + drawHeight - (yy - ymin) / (ymax - ymin) * drawHeight;
      if (opt->showGrid) {
        dev_setcolor(opt->gridColor);
        dev_line(drawOffsetX, tickPosition, drawOffsetX + drawWidth - 1, tickPosition);
      }
      dev_setcolor(opt->fgColor);
      dev_line(drawOffsetX, tickPosition, drawOffsetX + textWidth1, tickPosition);
      cmd_chart_fstr(yy, buf);
      dev_setxy(drawOffsetX - dev_textwidth(buf) - textWidth1, tickPosition - textHeight/2, 0);
      dev_print(buf);
    }

    // x-axis: calculate spacing between ticks which leads to a "nice" labeling
    if (opt->type == 2) {
      // bar chart
      nTicks = ycount;
    } else {
      nTicks = (var_num_t)drawWidth / (textWidth5*1.5);
    }
    stepSize = (xmax - xmin) / nTicks;
    exponent = floor(log10(stepSize));
    fraction = stepSize / pow(10.0, exponent);

    if (fraction <= 1) {
      fraction = 1;
    } else if (fraction <= 2) {
      fraction = 2;
    } else if (fraction <= 5) {
      fraction = 5;
    } else {
      fraction = 10;
    }

    stepSize = fraction * pow(10, exponent);
    axisStart = floor(xmin/stepSize) * stepSize;
    axisEnd = ceil(xmax/stepSize) * stepSize;

    if (axisStart < xmin) {
      axisStart = axisStart + stepSize;
    }
    if (axisEnd > xmax) {
      axisEnd = axisEnd - stepSize;
    }
    if (drawOffsetX + (axisEnd - xmin) / (xmax - xmin) * drawWidth > x2 - textWidth5/2) {
      // Prevent that last tick is to close to the right side of the plot
      axisEnd = axisEnd - stepSize;
    }

    // draw ticks and labels
    for (var_num_t xx = axisStart; xx <= axisEnd ; xx += stepSize) {
      int tickPosition = drawOffsetX + (xx - xmin) / (xmax - xmin) * drawWidth;
      if (opt->showGrid) {
        dev_setcolor(opt->gridColor);
        dev_line(tickPosition, drawOffsetY + drawHeight, tickPosition, drawOffsetY);
      }
      dev_setcolor(opt->fgColor);
      dev_line(tickPosition, drawOffsetY + drawHeight, tickPosition, drawOffsetY + drawHeight - textWidth1);
      cmd_chart_fstr(xx, buf);
      dev_setxy(tickPosition - dev_textwidth(buf)/2, y2 - textHeight, 0);
      dev_print(buf);
    }
  }

  // Draw data

  // View port will be used to clip lines
  // Save view port size
  int32_t x1_old = dev_Vx1;
  int32_t y1_old = dev_Vy1;
  int32_t x2_old = dev_Vx2;
  int32_t y2_old = dev_Vy2;
  dev_viewport(drawOffsetX + 1, drawOffsetY + 1, drawOffsetX + drawWidth - 1, drawOffsetY + drawHeight - 1);

  switch (opt->type) {
  case 1:
    // Line plot
    dev_settextcolor(opt->lineColor, opt->bgColor);
    for (int ii = 0; ii < ycount - 1; ii++) {
      dev_line(pts[ii * 2], pts[ii * 2 + 1], pts[ii * 2 + 2], pts[ii * 2 + 3]);
    }
    break;
  case 2:
    // Bar chart
    barWidth2 = drawWidth / ycount / 2 - textWidth1;
    barWidth2 = barWidth2 < 1 ? 1 : barWidth2;
    for (int ii = 0; ii < ycount; ii++) {
      dev_setcolor(color);
      color = (color + 1) % 16;
      dev_rect(pts[ii * 2] - barWidth2, pts[ii * 2 + 1], pts[ii * 2] + barWidth2, drawOffsetY + drawHeight, 1);
      dev_setcolor(0);
      dev_rect(pts[ii * 2] - barWidth2, pts[ii * 2 + 1], pts[ii * 2] + barWidth2, drawOffsetY + drawHeight, 0);
    }
    break;
  case 5:
    // point plot
    dev_settextcolor(opt->markerColor, opt->bgColor);
    for (int ii = 0; ii < ycount; ii++) {
      if (pts[ii * 2] >= drawOffsetX && pts[ii * 2] <= drawOffsetX + drawWidth &&
          pts[ii * 2 + 1] >= drawOffsetY && pts[ii * 2 + 1] <= drawOffsetY + drawHeight) {
        dev_rect(pts[ii * 2] - opt->markerSize, pts[ii * 2 + 1] - opt->markerSize, pts[ii * 2] + opt->markerSize, pts[ii * 2 + 1] + opt->markerSize, 1);
      }
    }
  }
  dev_viewport(x1_old, y1_old, x2_old, y2_old);

  // Draw marks, values and box
  dev_settextcolor(opt->fgColor, opt->bgColor);
  if (opt->style & 0x2) {
    // box around plotting area
    dev_rect(drawOffsetX, drawOffsetY, drawOffsetX + drawWidth, drawOffsetY + drawHeight, 0);
  }
  if (opt->style & 0x1) {
    // marks and value
    for (int ii = 0; ii < ycount; ii++) {
      if (pts[ii * 2] >= drawOffsetX && pts[ii * 2] <= drawOffsetX + drawWidth &&
          pts[ii * 2 + 1] >= drawOffsetY && pts[ii * 2 + 1] <= drawOffsetY + drawHeight) {
        dev_rect(pts[ii * 2] - opt->markerSize, pts[ii * 2 + 1] - opt->markerSize, pts[ii * 2] + opt->markerSize, pts[ii * 2 + 1] + opt->markerSize, 1);
        cmd_chart_fstr(yvals[ii], buf);
        dev_setxy(pts[ii * 2] - dev_textwidth(buf)/2, pts[ii * 2 + 1] + opt->markerSize, 0);
        dev_print(buf);
      }
    }
  }
  if (opt->style & 0x4) {
    // marks
    dev_settextcolor(opt->markerColor, opt->bgColor);
    for (int ii = 0; ii < ycount; ii++) {
      if (pts[ii * 2] >= drawOffsetX && pts[ii * 2] <= drawOffsetX + drawWidth &&
          pts[ii * 2 + 1] >= drawOffsetY && pts[ii * 2 + 1] <= drawOffsetY + drawHeight) {
        dev_rect(pts[ii * 2] - opt->markerSize, pts[ii * 2 + 1] - opt->markerSize, pts[ii * 2] + opt->markerSize, pts[ii * 2 + 1] + opt->markerSize, 1);
      }
    }
  }
  free(pts);
}



//
// PLOT xArray, yArray [, optionsMap]
// PLOT xmin, xmax [, optionsMap] USE ...
//
void cmd_plot() {
  var_num_t x, xmin = 0, xmax = 0, dx, xstep;
  var_num_t *yt, *xt;
  var_int_t count = 0, i, border;
  bcip_t use_ip, exit_ip;
  int prev_fgcolor = dev_fgcolor;
  int prev_bgcolor = dev_bgcolor;
  var_t arg1, arg2;
  var_p_t optionsMap;
  int x1 = 0, y1 = 0, x2 = os_graf_mx, y2 = os_graf_my;
  struct ChartOptions opt = {1, 6, 0, 15, 0, 0, 7, 0, 0, 0, 0, 0, dev_textwidth("0")/3, 0};
  int plotFunction = 0;

  v_init(&arg1);
  eval(&arg1);
  IF_ERR_RETURN;
  par_getcomma();
  IF_ERR_RETURN;
  v_init(&arg2);
  eval(&arg2);
  IF_ERR_RETURN;

  if (arg1.type == V_ARRAY && arg2.type == V_ARRAY) {
    count = v_asize(&arg1);
    if (v_asize(&arg2) != count) {
      v_free(&arg1);
      v_free(&arg2);
      rt_raise("PLOT: Arrays must have same size");
      return;
    }
    yt = (var_num_t*) malloc(sizeof(var_num_t) * count);
    xt = (var_num_t*) malloc(sizeof(var_num_t) * count);

    for (int i = 0; i < count; i++) {
      xt[i] = v_getval(v_elem(&arg1, i));
      yt[i] = v_getval(v_elem(&arg2, i));
    }

    v_free(&arg1);
    v_free(&arg2);
  }
  else {
    xmin = v_getval(&arg1);
    xmax = v_getval(&arg2);
    v_free(&arg1);
    v_free(&arg2);
    plotFunction = 1;
  }

  if (code_peek() == kwTYPE_SEP) {
    // optional optionsMap
    par_getcomma();
    IF_PROG_ERR_RTN;
    if (code_isvar()) {
      optionsMap = code_getvarptr();
      if (optionsMap->type == V_MAP) {
        x1 = map_get_int(optionsMap, "x1", 0);
        y1 = map_get_int(optionsMap, "y1", 0);
        x2 = map_get_int(optionsMap, "x2", os_graf_mx);
        y2 = map_get_int(optionsMap, "y2", os_graf_my);
        opt.type = map_get_int(optionsMap, "type", 1);
        opt.style = map_get_int(optionsMap, "style", 6);
        opt.fgColor = map_get_int(optionsMap, "fgColor", 0);
        opt.bgColor = map_get_int(optionsMap, "bgColor", 15);
        opt.lineColor = map_get_int(optionsMap, "lineColor", 0);
        opt.markerColor = map_get_int(optionsMap, "markerColor", 0);
        opt.gridColor = map_get_int(optionsMap, "gridColor", 7);
        opt.xmin = map_get_num(optionsMap, "xmin", 0);
        opt.xmax = map_get_num(optionsMap, "xmax", 0);
        opt.ymin = map_get_num(optionsMap, "ymin", 0);
        opt.ymax = map_get_num(optionsMap, "ymax", 0);
        opt.showGrid = map_get_int(optionsMap, "showGrid", 0);
        opt.markerSize = map_get_int(optionsMap, "markerSize", dev_textwidth("0")/3);
        opt.count = map_get_int(optionsMap, "count", 0);
      }
    }
  }

  if (plotFunction) {
    // plotting a function requires USE
    if (code_peek() == kwUSE) {
      code_skipnext();
      use_ip = code_getaddr();
      exit_ip = code_getaddr();
    } else {
      rt_raise("PLOT: Missing USE keyword");
      return;
    }

    // .................
    border = dev_textwidth("00000");
    dx = ABS(xmax - xmin);
    count = opt.count;
    if (count <= 0) {
      count = os_graf_mx - border;
    }
    xstep = dx / (var_num_t) count;

    yt = (var_num_t*) malloc(sizeof(var_num_t) * count);
    xt = (var_num_t*) malloc(sizeof(var_num_t) * count);

    // execute user's expression for each element
    // get y values
    if (use_ip != INVALID_ADDR) {
      var_t v;

      for (i = 0, x = xmin; i < count && !prog_error; i++, x += xstep) {
        v_init(&v);
        v_setreal(&v, x);
        exec_usefunc(&v, use_ip);
        xt[i] = x;
        yt[i] = v_getreal(&v);
        v_free(&v);
      }

      // jmp to correct location
      code_jump(exit_ip);
    }
  }
  if (!prog_error) {
    chart_draw(x1, y1, x2, y2, yt, count, xt, count, &opt);
  }

  free(xt);
  free(yt);
  dev_settextcolor(prev_fgcolor, prev_bgcolor);
}

//
//  CHART chart-type, v() [, mark-type [, x1, y1, x2, y2]]
//
//  chart-type
//      1 = line-chart
//      2 = bar-chart
//
//  mark-type (bit-mask)
//      0 = none
//      1 = labels
//      2 = ruler
//
//
//  CHART
//
void cmd_chart() {
  int32_t prev_fgcolor = dev_fgcolor;
  int32_t prev_bgcolor = dev_bgcolor;
  int x1 = 0;
  int y1 = 0;
  int x2 = os_graf_mx;
  int y2 = os_graf_my;
  struct ChartOptions opt = {1, 2, 0, 15, 0, 0, 7, 0, 0, 0, 0, 0, dev_textwidth("0")/3, 0};

  // chart type
  opt.type = par_getint(); IF_PROG_ERR_RTN;
  par_getcomma();           IF_PROG_ERR_RTN;

  // array
  var_t *var_p = par_getvarray(); IF_PROG_ERR_RTN;
  if (!var_p || var_p->type != V_ARRAY) {
    err_varisnotarray();
    return;
  }

  // optional labels-flag
  if (code_peek() == kwTYPE_SEP) {
    par_getcomma();         IF_PROG_ERR_RTN;
    opt.style = par_getint();   IF_PROG_ERR_RTN;

    // optional x1,y1,x2,y2
    if (code_peek() == kwTYPE_SEP) {
      par_getcomma();       IF_PROG_ERR_RTN;
      x1 = par_getint();    IF_PROG_ERR_RTN;
      par_getcomma();       IF_PROG_ERR_RTN;
      y1 = par_getint();    IF_PROG_ERR_RTN;
      par_getcomma();       IF_PROG_ERR_RTN;
      x2 = par_getint();    IF_PROG_ERR_RTN;
      par_getcomma();       IF_PROG_ERR_RTN;
      y2 = par_getint();    IF_PROG_ERR_RTN;
    }
  } else {
    opt.style = 2;
  }

  // get array's values
  int count = v_asize(var_p);
  var_num_t *vals = (var_num_t *) malloc(sizeof(var_num_t) * count);
  for (int i = 0; i < count; i++) {
    var_t *elem_p = v_elem(var_p, i);
    if (prog_error) {
      free(vals);
      return;
    }
    switch (elem_p->type) {
    case V_INT:
      vals[i] = elem_p->v.i;
      break;
    case V_NUM:
      vals[i] = elem_p->v.n;
      break;
    case V_STR:
      vals[i] = v_getreal(elem_p);
      break;
    default:
      err_typemismatch();
      free(vals);
      return;
    }
  }

  chart_draw(x1, y1, x2, y2, vals, count, NULL, 0, &opt);

  free(vals);
  dev_settextcolor(prev_fgcolor, prev_bgcolor);
}
