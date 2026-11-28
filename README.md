РАСПИНОВКА ПЕРЕДАТЧИКА
FS1000A DATA - GPIO5

РАСПИНОВКА ПРИЁМНИКА
XY-MK-5V DATA - GPIO4
Реле IN - GPIO14

ПРОШИВКА

flash\flash.bat -Sketch transmitter -Port COM5 -Pair home
flash\flash.bat -Sketch receiver -Port COM6 -Pair home
