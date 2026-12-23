TARGET = usb_audio_i2s

# STM32F446RET6 (512KB flash, 128kB RAM, 168MHz, LQFP64)
CPU_TARGET = STM32F446xE
ASM_SOURCES =  startup_stm32f446xx.s
LDSCRIPT = STM32F446RETX_FLASH.ld

# select the output DAC
# DAC_TARGET = DAC_PCM5102A
DAC_TARGET = DAC_UDA1334ATS

# C defines
C_DEFS =  \
-DUSE_HAL_DRIVER \
-D$(CPU_TARGET) \
-DSTM32F446xx \
-DHSE_VALUE=8000000U \
-D$(DAC_TARGET) \
-DUSE_MCLK_OUT
# Note : F446 I2S2_MCK outputs on PC6 (AF5_SPI2); HSE is active oscillator (BYPASS)

# Build with GNU Arm Embedded Toolchain (arm-none-eabi-gcc / make) and st-flash
# from stlink (https://github.com/stlink-org/stlink).
# Run 'make all' to build and 'make flash' to flash the MCU.

# Leave TOOLCHAIN empty to use arm-none-eabi-* from PATH, or override it:
#   make TOOLCHAIN=/path/to/stm32cubeide/.../tools/bin all
TOOLCHAIN ?=
TC_BIN = $(addsuffix /,$(TOOLCHAIN))

CC = $(TC_BIN)arm-none-eabi-gcc
AS = $(TC_BIN)arm-none-eabi-gcc -x assembler-with-cpp
CP = $(TC_BIN)arm-none-eabi-objcopy
SZ = $(TC_BIN)arm-none-eabi-size

HEX = $(CP) -O ihex
BIN = $(CP) -O binary -S
 
#######################################
# CFLAGS
#######################################
CPU = -mcpu=cortex-m4

FPU = -mfpu=fpv4-sp-d16

FLOAT-ABI = -mfloat-abi=hard

MCU = $(CPU) -mthumb $(FPU) $(FLOAT-ABI)

AS_DEFS = 
AS_INCLUDES = 

DEBUG = 0
OPT = -O2

BUILD_DIR = ./build

C_SOURCES =  \
src/main.c \
src/usbd_conf.c \
src/usbd_desc.c \
src/usbd_audio_if.c \
src/stm32f4xx_it.c \
src/system_stm32f4xx.c \
drivers/usb/Core/Src/usbd_core.c \
drivers/usb/Core/Src/usbd_ctlreq.c \
drivers/usb/Core/Src/usbd_ioreq.c \
drivers/usb/Class/AUDIO/Src/usbd_audio.c \
drivers/BSP/bsp_misc.c \
drivers/BSP/bsp_audio.c \
drivers/BSP/ssd1306.c \
drivers/BSP/eq.c \
drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_pcd.c \
drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_pcd_ex.c \
drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_ll_usb.c \
drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_i2s.c \
drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_i2s_ex.c \
drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_i2c.c \
drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_tim.c \
drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_tim_ex.c \
drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_rcc.c \
drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_rcc_ex.c \
drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_flash.c \
drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_flash_ex.c \
drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_flash_ramfunc.c \
drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_gpio.c \
drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_dma_ex.c \
drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_dma.c \
drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_pwr.c \
drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_pwr_ex.c \
drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_cortex.c \
drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal.c \
drivers/STM32F4xx_HAL_Driver/Src/stm32f4xx_hal_exti.c

C_INCLUDES =  \
-Isrc \
-Idrivers/BSP \
-Idrivers/usb/Core/Inc \
-Idrivers/usb/Class/AUDIO/Inc \
-Idrivers/CMSIS/Device/ST/STM32F4xx/Include \
-Idrivers/CMSIS/Include \
-Idrivers/STM32F4xx_HAL_Driver/Inc \
-Idrivers/STM32F4xx_HAL_Driver/Inc/Legacy


ASFLAGS = $(MCU) $(AS_DEFS) $(AS_INCLUDES) $(OPT) -Wall -fdata-sections -ffunction-sections

CFLAGS = $(MCU) $(C_DEFS) $(C_INCLUDES) $(OPT) -Wall -fdata-sections -ffunction-sections

ifeq ($(DEBUG), 1)
CFLAGS += -g -gdwarf-2
endif


# Generate dependency information
CFLAGS += -MMD -MP -MF"$(@:%.o=%.d)"


# libraries
LIBS = -lc -lm -lnosys 
LIBDIR = 
LDFLAGS = $(MCU) -specs=nano.specs  -u _printf_float -T$(LDSCRIPT) $(LIBDIR) $(LIBS) -Wl,-Map=$(BUILD_DIR)/$(TARGET).map,--cref -Wl,--gc-sections

# default action: build all
all: $(BUILD_DIR)/$(TARGET).elf $(BUILD_DIR)/$(TARGET).hex $(BUILD_DIR)/$(TARGET).bin


# list of objects
OBJECTS = $(addprefix $(BUILD_DIR)/,$(notdir $(C_SOURCES:.c=.o)))
vpath %.c $(sort $(dir $(C_SOURCES)))

# list of ASM program objects
OBJECTS += $(addprefix $(BUILD_DIR)/,$(notdir $(ASM_SOURCES:.s=.o)))
vpath %.s $(sort $(dir $(ASM_SOURCES)))

$(BUILD_DIR)/%.o: %.c Makefile | $(BUILD_DIR) 
	$(CC) -c $(CFLAGS) -Wa,-a,-ad,-alms=$(BUILD_DIR)/$(notdir $(<:.c=.lst)) $< -o $@

$(BUILD_DIR)/%.o: %.s Makefile | $(BUILD_DIR)
	$(AS) -c $(CFLAGS) $< -o $@

$(BUILD_DIR)/$(TARGET).elf: $(OBJECTS) Makefile
	$(CC) $(OBJECTS) $(LDFLAGS) -o $@
	$(SZ) $@

$(BUILD_DIR)/%.hex: $(BUILD_DIR)/%.elf | $(BUILD_DIR)
	$(HEX) $< $@
	
$(BUILD_DIR)/%.bin: $(BUILD_DIR)/%.elf | $(BUILD_DIR)
	$(BIN) $< $@	
	
$(BUILD_DIR):
	mkdir $@		

clean:
	-rm -fR $(BUILD_DIR)
  
flash:
	-st-flash --reset write $(BUILD_DIR)/$(TARGET).bin 0x08000000

# dependencies
-include $(wildcard $(BUILD_DIR)/*.d)

