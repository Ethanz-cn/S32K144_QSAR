#====================================================================================================
#
#    @file        compiler_options.mak
#    @version     1.0.1
#
#    @brief       Integration Framework - Make file used for storing compile and link options
#    @details     This file contains compiler specific options for building the system 
#
#    Platform        : ARM
#    Build Version   : S32K14x_MCAL_1_0_1_RTM_ASR_REL_4_3_REV_0001_20190620
#
#   (c) Copyright 2006-2016 Freescale Semiconductor, Inc. 
#       Copyright 2017 - 2018 NXP
#       All Rights Reserved.
#
#    This file contains sample code only. It is not part of the production code deliverables.
#
#====================================================================================================
#

PRJFLAG :=-D$(DERIVATIVE)

SUBDERIVATIVE_NAME=-DDERIVATIVE_$(DERIVATIVE)

OBJ_FILE_SUFFIX = o
LIB_FILE_SUFFIX = lib

.SUFFIXES:            # Delete the default suffixes
.SUFFIXES: .c .h .$(OBJ_FILE_SUFFIX) .$(LIB_FILE_SUFFIX)

cpopt      += $(addprefix -I, $(INCLUDE_DIRS)) 
cpopt      += -DSCHM_USE_MACROS

MAPFILE = $(call winpath, $(OUT_DIR)/$(SAMPLE_APP_NAME).map)
EXE_EXT := elf


ifeq ($(TOOLCHAIN),gcc)
#\/----------------------------------------------------- GCC START -----------------------------------------------------\/
clib           := $(call winpath, $(TOOLCHAIN_DIR)/arm-none-eabi/lib/thumb)
clib   +=$(call winpath, $(TOOLCHAIN_DIR)/arm-none-eabi/newlib/lib)

proc :=   -mcpu=cortex-m4    


CC         := $(call winpath, $(TOOLCHAIN_DIR)/bin/arm-none-eabi-gcc.exe)
LD         := $(call winpath, $(TOOLCHAIN_DIR)/bin/arm-none-eabi-gcc.exe)
AS         := $(call winpath, $(TOOLCHAIN_DIR)/bin/arm-none-eabi-gcc.exe)


# Compiler paths
cbin       := $(TOOLCHAIN_DIR)
cinc       := $(TOOLCHAIN_DIR)/include/arm
clibinc    := .
ceabinc    := .
ceablib    := .


ccopt      := $(PRJFLAG) \
              $(MODEFLAG) \
              -DLINARO \
              -DOSGCCARM \
              $(SUBDERIVATIVE_NAME) \
              -DEU_DISABLE_ANSILIB_CALLS \
              -c \
              -ggdb3 \
              -mthumb \
              -mlittle-endian \
              -fomit-frame-pointer \
              -fno-common \
              -Wall \
              -Wextra \
              -Wstrict-prototypes \
              -Wno-sign-compare \
              -fstack-usage \
              -fdump-ipa-all \
              -Werror=implicit-function-declaration \
              -std=gnu99

ASR_OS_FLAG := AUTOSAR_OS_NOT_USED
ccopt += -D$(ASR_OS_FLAG)

              
asopt    :=   -c \
              -mthumb \
              -x assembler-with-cpp
  
# Preprocessor options
cpopt      :=  -I$(cinc) \
               -I$(clib) \
               -I$(clibinc) \
               -I$(ceabinc)

ldopt  :=    -e _start \
                    $(addprefix -L , $(clib)) \
                    $(addprefix -B , $(clib)) \
                    --disable-newlib-supplied-syscalls \
                    -specs=nosys.specs -u _printf_float -u _scanf_float \
                    -nostartfiles -static -lc -lnosys


        proc :=   -mcpu=cortex-m4    
    
        ccopt   :=  $(ccopt) \
                    $(proc) \
                    -Os \
                    $(MODEFLAG) \
                    -msoft-float \
#                    -mfloat-abi=soft \
#                    -fdump-ipa-all \
#                    -fstack-usage \
#                    -lc

         asopt  :=  $(asopt) \
                    $(proc) \
                    $(MODEFLAG)
                     
                     
         ldopt  :=  $(ldopt)



#/\----------------------------------------------------- GCC END -----------------------------------------------------/\

endif
# $(compiler) == gcc
