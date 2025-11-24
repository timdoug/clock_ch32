TARGET_MCU = CH32V003
TARGET = clock
CH32V003FUN = /Users/timdoug/ch32fun

include $(CH32V003FUN)/ch32fun/ch32fun.mk

flash : cv_flash
clean : cv_clean
