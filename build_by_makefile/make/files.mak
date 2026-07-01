#====================================================================================================
#
#    @file        files.mak
#    @version     1.0.1
#
#    @brief       Integration Framework - files to be build for the current application.
#    @details     List of files to be built for the Leds Sample Application.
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


################################################################################
# Additional test specific C compiler options
################################################################################
CCOPT           +=

################################################################################
# Additional test specific linker options
################################################################################
LDOPT           +=

################################################################################
# Custom libraries
################################################################################
LIBS            +=

################################################################################
# Path to the linker definition file
################################################################################

LINKER_DEFS_GCC_FLASH  :=    $(LINKCMD_DEV_DIR)/autosar_flash_144.gld
LINKER_DEFS      :=    $(LINKER_DEFS_GCC_FLASH)


################################################################################
# Add Platform specific statup and vector files
################################################################################

SRC_FILES       +=  $(DEV_DIR)/Main/src/main.c                    
INCLUDE_DIRS    +=  $(DEV_DIR)/Main/inc

#include services source files and header folders to build system
SRC_FILES += $(DEV_SERVICES_SRC)/string/StringLib.c
INCLUDE_DIRS    +=  $(DEV_SERVICES_INC)/string


INCLUDE_DIRS    +=  $(DEV_STARTUP_INC)
INCLUDE_DIRS    += $(DEV_STARTUP_INC)/S32K144/
SRC_STARTUP_FILES += $(wildcard $(DEV_STARTUP_SRC)/*.c)
SRC_STARTUP_FILES += $(wildcard $(DEV_STARTUP_SRC)/m4/*.c)
SRC_STARTUP_FILES += $(wildcard $(DEV_STARTUP_SRC)/m4/*.s)
SRC_FILES +=  $(SRC_STARTUP_FILES)	

#eb mcal modules
INCLUDE_DIRS    += $(DEV_MCAL_INC)/Mcal_Modules/Base/generate_PC/include
INCLUDE_DIRS    += $(DEV_MCAL_INC)/Mcal_Modules/Base/include
INCLUDE_DIRS    += $(DEV_MCAL_INC)/Mcal_Modules/MCU/include
SRC_MCAL_FILES += $(wildcard $(DEV_MCAL_SRC)/Mcal_Modules/MCU/src/*.c)

#eb mcal generate config
INCLUDE_DIRS    += $(DEV_MCAL_INC)/Mcal_Cfg/output/generated/include
SRC_MCAL_FILES += $(wildcard $(DEV_MCAL_SRC)/Mcal_Cfg/output/generated/src/*.c)

SRC_FILES +=  $(SRC_MCAL_FILES)	



