#====================================================================================================
#
#    @file        config.mak
#    @version     1.0.1
#
#    @brief       Integration Framework - Build configuration file
#    @details     This file contains specific macro's for make system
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
# Setup default paths and settings if local_config.mak not defined
################################################################################

################################################################################
# Disable error logging by default
################################################################################
ifeq ($(strip $(BUILD_LOG)),)
BUILD_LOG = None
endif

################################################################################
# Setup development directory
################################################################################
DEV_DIR := ../$(ROOT_DIR)

################################################################################
# Path to the root directory of development structure
################################################################################
BUILD_DIR := $(ROOT_DIR)
LINKCMD_DEV_DIR := $(DEV_DIR)/build_by_makefile/linkfiles

################################################################################
# Setup internal directories
################################################################################
MAKE_DEV_DIR := $(BUILD_DIR)/make

################################################################################
# Setup directories
################################################################################
DEV_STARTUP_SRC   :=  $(DEV_DIR)/build_by_makefile/src/startup
DEV_STARTUP_INC   :=  $(DEV_DIR)/build_by_makefile/include/startup

DEV_SERVICES_SRC  :=  $(DEV_DIR)/build_by_makefile/src/services
DEV_SERVICES_INC  :=  $(DEV_DIR)/build_by_makefile/include/services


DEV_MCAL_SRC  :=  $(DEV_DIR)/BSW/Mcal
DEV_MCAL_INC  :=  $(DEV_DIR)/BSW/Mcal

################################################################################
# Disable error logging by default
################################################################################
ifeq ($(strip $(BUILD_LOG)),)
BUILD_LOG = None
endif

################################################################################
# Compiler used (default is GCC)
################################################################################
ifeq ($(TOOLCHAIN),)
# GCC used
TOOLCHAIN := gcc
endif

################################################################################
# MCU family name (S12X, MPC etc.)
################################################################################
MCU_FAMILY = ARM

BUILD_SOURCE=Plugin
TOOLCHAIN_VERSION=OFF


