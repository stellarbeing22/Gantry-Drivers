################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../helpers/src/servo.c \
../helpers/src/stepper.c \
../helpers/src/uart.c 

OBJS += \
./helpers/src/servo.o \
./helpers/src/stepper.o \
./helpers/src/uart.o 

C_DEPS += \
./helpers/src/servo.d \
./helpers/src/stepper.d \
./helpers/src/uart.d 


# Each subdirectory must supply rules for building sources it contributes
helpers/src/%.o helpers/src/%.su helpers/src/%.cyclo: ../helpers/src/%.c helpers/src/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m3 -std=gnu11 -g3 -DDEBUG -DSTM32F103RBTx -DSTM32 -DSTM32F1 -c -I../Inc -I"/home/stellarbeing22/core/GANTRY/Gantry/helpers/inc" -I"/home/stellarbeing22/core/GANTRY/Gantry/helpers/utils" -I"/home/stellarbeing22/core/GANTRY/Gantry/drivers/inc" -I"/home/stellarbeing22/core/GANTRY/Gantry/drivers/src" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-helpers-2f-src

clean-helpers-2f-src:
	-$(RM) ./helpers/src/servo.cyclo ./helpers/src/servo.d ./helpers/src/servo.o ./helpers/src/servo.su ./helpers/src/stepper.cyclo ./helpers/src/stepper.d ./helpers/src/stepper.o ./helpers/src/stepper.su ./helpers/src/uart.cyclo ./helpers/src/uart.d ./helpers/src/uart.o ./helpers/src/uart.su

.PHONY: clean-helpers-2f-src

