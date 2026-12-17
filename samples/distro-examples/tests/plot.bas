' Creates 4 different plots side-by-side

color 0,15
cls

t = textWidth("0")

' Plot 1 - Chart plot
y = [2,3,4,5,6,7,8,9,10,11,12]
chart 2, y, 3, 1,1, xmax/2 - t, ymax/2 - t


' Plot 2 - Point plot (zoomed in)
x = [1,2,3,4,5]*1.4
y = [2,3,4,5,6]

opt.type = 5
opt.style = 3
opt.ymin = 2.5
opt.ymax = 5.5
opt.xmin = -2
opt.xmax = 11
opt.x1 = xmax/2 + t
opt.y1 = 0
opt.x2 = xmax - t
opt.y2 = ymax/2 - t
opt.showGrid = 1
opt.gridColor = 7

plot x, y, opt

' Plot 3 - Line Plot white on black with auto limits
opt.ymin = 0
opt.ymax = 0
opt.xmin = 0
opt.xmax = 0
opt.x1 = 1
opt.y1 = ymax/2 + t
opt.x2 = xmax/3 - t
opt.y2 = ymax - t
opt.type = 1
opt.style = 6
opt.fgColor = 15
opt.bgColor = 0
opt.lineColor = 8
opt.markerSize = t/2
opt.markerColor = 9
opt.showGrid = 0

rect 0, ymax/2, xmax/3, ymax, 0 filled  ' black background
plot x, y, opt

' Plot 4 - Two line plots (zoomed out)
opt.ymin = 0
opt.ymax = 10
opt.xmin = 0
opt.xmax = 10
opt.x1 = xmax/3 + t
opt.y1 = ymax/2 + t
opt.x2 = xmax*2/3 - t
opt.y2 = ymax - t
opt.type = 1
opt.style = 2
opt.lineColor = 13
opt.markerColor = 0
opt.fgColor = 0
opt.bgColor = 15
opt.markerSize = 3
opt.showGrid = 0

plot x,y, opt

x = [1,2,3,4,5]*1.9
y = [1,3,4.5,8,9]
opt.lineColor = 6

plot x, y, opt

' Plot 5 - Function plot
opt.ymin = 0
opt.ymax = 0
opt.xmin = 0
opt.xmax = 0
opt.x1 = xmax*2/3 + t
opt.y1 = ymax/2 + t
opt.x2 = xmax - t
opt.y2 = ymax - t
opt.type = 1
opt.style = 2
opt.lineColor = 9
opt.markerColor = 0
opt.fgColor = 0
opt.bgColor = 15
opt.markerSize = 3
opt.showGrid = 0
opt.count = 20

def f(x) = sin(x)

plot 0, 2*pi, opt use f(x)

at xmax, ymax - TEXTHEIGHT("W")