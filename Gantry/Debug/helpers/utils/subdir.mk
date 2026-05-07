################################################################################
# Automatically-generated file. Do not edit!
# Toolchain: GNU Tools for STM32 (13.3.rel1)
################################################################################

# Add inputs and outputs from these tool invocations to the build variables 
C_SRCS += \
../helpers/utils/timer.c 

OBJS += \
./helpers/utils/timer.o 

C_DEPS += \
./helpers/utils/timer.d 


# Each subdirectory must supply rules for building sources it contributes
helpers/utils/%.o helpers/utils/%.su helpers/utils/%.cyclo: ../helpers/utils/%.c helpers/utils/subdir.mk
	arm-none-eabi-gcc "$<" -mcpu=cortex-m3 -std=gnu11 -g3 -DDEBUG -DSTM32F103RBTx -DSTM32 -DSTM32F1 -c -I../Inc -I"/home/stellarbeing22/core/GANTRY/Gantry/helpers/inc" -I"/home/stellarbeing22/core/GANTRY/Gantry/helpers/utils" -I"/home/stellarbeing22/core/GANTRY/Gantry/drivers/inc" -I"/home/stellarbeing22/core/GANTRY/Gantry/drivers/src" -O0 -ffunction-sections -fdata-sections -Wall -fstack-usage -fcyclomatic-complexity -MMD -MP -MF"$(@:%.o=%.d)" -MT"$@" --specs=nano.specs -mfloat-abi=soft -mthumb -o "$@"

clean: clean-helpers-2f-utils

clean-helpers-2f-utils:
	-$(RM) ./helpers/utils/timer.cyclo ./helpers/utils/timer.d ./helpers/utils/timer.o ./helpers/utils/timer.su

.PHONY: clean-helpers-2f-utils

