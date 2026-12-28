' Plot random values between 0 and 100 and the average

const DELAY_TIME = 50

DEF randlohi(lo, hi) = (RND * (hi - lo + 1))\1 + lo 

color 15,0
cls

opt.type = 1
opt.style = 2
opt.x1 = xmax/2 - 300
opt.y1 = ymax/2 - 200
opt.x2 = xmax/2 + 300
opt.y2 = ymax/2 + 200
opt.ymin = 0
opt.ymax = 100
opt.fgColor = 15
opt.bgColor = 0
opt.lineColor = 11
opt.markerSize = 2
opt.markerColor = 9
opt.showGrid = 1
opt.gridColor = 8

while(1)
  ii = ii + 1
  y << randlohi(0,100)
  x << ii
  avg << statmean(y)

  cls
  opt.type = 5
  plot x,y, opt

  opt.type = 1
  plot x, avg, opt

  showpage
  delay(DELAY_TIME)
wend
