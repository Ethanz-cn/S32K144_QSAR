/**
*   @file    Fls_PBcfg.c
*   @implements Fls_PBcfg.c_Artifact
*   @version 1.0.5
*
*   @brief   AUTOSAR Fls - AUTOSAR Module Flash Driver.
*   @details Definitions of all post-build configuration structures.
*
*   @addtogroup FLS
*   @{
*/
/*==================================================================================================
*   Project              : AUTOSAR 4.3 MCAL
*   Platform             : ARM
*   Peripheral           : IPV_FTFE
*   Dependencies         : 
*
*   Autosar Version      : 4.3.1
*   Autosar Revision     : ASR_REL_4_3_REV_0001
*   Autosar Conf.Variant :
*   SW Version           : 1.0.5
*   Build Version        : S32K1XX_MCAL_1_0_5_RTM_ASR_REL_4_3_REV_0001_31-Jul-23
*
*   (c) Copyright 2006-2023 Freescale Semiconductor, Inc. 
*   Copyright 2017-2023 NXP
*   All Rights Reserved.
==================================================================================================*/
/*==================================================================================================
==================================================================================================*/

#ifdef __cplusplus
extern "C"{
#endif

/**
* @page misra_violations MISRA-C:2004 violations
*
* @section fls_pbcfg_c_REF_1
* Violates MISRA 2004 Advisory Rule 19.1, Only preprocessor statements and comments before 
* '#include'
* Because of Autosar requirement MEMMAP003 of memory mapping.
* 
* @section fls_pbcfg_c_REF_2
* Violates MISRA 2004 Required Rule 11.1, Conversions involing function pointers must be to/from integral types.
* This violation is due to FLS213.
* 
* @section fls_pbcfg_c_REF_3
* Violates MISRA 2004 Advisory Rule 11.4, A cast should not be performed between a pointer to object type
* and a different pointer to object type.
* This violation is due to FLS213.
* 
* @section fls_pbcfg_c_REF_4
* Violates MISRA 2004 Required Rule 8.8, Object/function previously declared.
* The rule 8.8 requires that 'An external object or function shall be declared in one and only one file'.
* This requirement is fulfilled since the function is declared as external in and only in one configuration 
* C file (Fls_Cfg.c or Fls_PBcfg.c). There is no need to put the declaration into Fls_Cfg.h and made it 
* accessible for all modules which includes Fls.h/Fls_Cfg.h.
* 
* @section fls_pbcfg_c_REF_5
* Violates MISRA 2004 Required Rule 8.10, Could be made static.  
* Making FlsConfigSet_0 static would make it unaccessible to the application.
*
* @section fls_pbcfg_c_REF_6
* Violates MISRA 2004 Required Rule 20.2, Re-use of C90 identifier pattern.
* This is just a matter of a symbol specified in the configuration.
* 
* @section fls_pbcfg_c_REF_7
* Violates MISRA 2004 Required Rule 8.8,
* An external object or function shall be declared in one and only one file.
* Possible MISRA error if the same callback function or variable name is used in multiple configuration variants. 
* Callback function/variable name is set by the driver user so this cannot be fixed by updating the driver code.
*
* @section fls_pbcfg_c_REF_8
* Violates MISRA 2004 Advisory Rule 11.3, A cast should not be performed between a pointer type and
* an integral type.
* This violation is due to FLS213.
* 
* @section [global]
* Violates MISRA 2004 Required Rule 5.1,
* Identifiers (internal and external) shall not rely on the significance of more than 31 characters. 
* The used compilers use more than 31 chars for identifiers.
*
* @section [global]
* Violates MISRA 2004 Required Rule 1.4, The compiler/linker shall be checked to ensure that
* 31 character significance and case sensitivity are supported for external identifiers
* This violation is due to the requirement that requests to have a file version check.
*
* @section [global]
* Violates MISRA 2004 Required Rule 19.15, Repeated include files, Precautions shall be taken in
* order to prevent the contents of a header file being included twice This is not a violation since
* all header files are protected against multiple inclusions
*  
*/

/*==================================================================================================
*                                        INCLUDE FILES
* 1) system and project includes
* 2) needed interfaces from external units
* 3) internal and external interfaces from this unit
==================================================================================================*/
#include "Fls.h"
#include "Reg_eSys_QSPI.h"
#include "Reg_eSys_FLASHC.h"
/*==================================================================================================
*                              SOURCE FILE VERSION INFORMATION
==================================================================================================*/
#define FLS_VENDOR_ID_CFG_C                      43
#define FLS_AR_RELEASE_MAJOR_VERSION_CFG_C       4
#define FLS_AR_RELEASE_MINOR_VERSION_CFG_C       3
#define FLS_AR_RELEASE_REVISION_VERSION_CFG_C    1
#define FLS_SW_MAJOR_VERSION_CFG_C               1
#define FLS_SW_MINOR_VERSION_CFG_C               0
#define FLS_SW_PATCH_VERSION_CFG_C               5

/*==================================================================================================
*                                     FILE VERSION CHECKS
==================================================================================================*/
/* Check if current file and Fls header file are of the same vendor */
#if (FLS_VENDOR_ID_CFG_C != FLS_VENDOR_ID)
    #error "Fls_PBcfg.c and Fls.h have different vendor ids"
#endif
/* Check if current file and Fls header file are of the same Autosar version */
#if ((FLS_AR_RELEASE_MAJOR_VERSION_CFG_C    != FLS_AR_RELEASE_MAJOR_VERSION) || \
     (FLS_AR_RELEASE_MINOR_VERSION_CFG_C    != FLS_AR_RELEASE_MINOR_VERSION) || \
     (FLS_AR_RELEASE_REVISION_VERSION_CFG_C != FLS_AR_RELEASE_REVISION_VERSION) \
    )
    #error "AutoSar Version Numbers of Fls_PBcfg.c and Fls.h are different"
#endif
/* Check if current file and Fls header file are of the same Software version */
#if ((FLS_SW_MAJOR_VERSION_CFG_C != FLS_SW_MAJOR_VERSION) || \
     (FLS_SW_MINOR_VERSION_CFG_C != FLS_SW_MINOR_VERSION) || \
     (FLS_SW_PATCH_VERSION_CFG_C != FLS_SW_PATCH_VERSION) \
    )
    #error "Software Version Numbers of Fls_PBcfg.c and Fls.h are different"
#endif

/* Check if current file and Reg_eSys_QSPI header file are of the same vendor */
#if (FLS_VENDOR_ID_CFG_C != ESYS_QSPI_VENDOR_ID)
    #error "Fls_PBcfg.c and Reg_eSys_QSPI.h have different vendor ids"
#endif
/* Check if current file and Reg_eSys_QSPI header file are of the same Autosar version */
#if ((FLS_AR_RELEASE_MAJOR_VERSION_CFG_C    != ESYS_QSPI_AR_RELEASE_MAJOR_VERSION) || \
     (FLS_AR_RELEASE_MINOR_VERSION_CFG_C    != ESYS_QSPI_AR_RELEASE_MINOR_VERSION) || \
     (FLS_AR_RELEASE_REVISION_VERSION_CFG_C != ESYS_QSPI_AR_RELEASE_REVISION_VERSION) \
    )
    #error "AutoSar Version Numbers of Fls_PBcfg.c and Reg_eSys_QSPI.h are different"
#endif
/* Check if current file and Reg_eSys_QSPI header file are of the same Software version */
#if ((FLS_SW_MAJOR_VERSION_CFG_C != ESYS_QSPI_SW_MAJOR_VERSION) || \
     (FLS_SW_MINOR_VERSION_CFG_C != ESYS_QSPI_SW_MINOR_VERSION) || \
     (FLS_SW_PATCH_VERSION_CFG_C != ESYS_QSPI_SW_PATCH_VERSION) \
    )
    #error "Software Version Numbers of Fls_PBcfg.c and Reg_eSys_QSPI.h are different"
#endif

/* Check if current file and Reg_eSys_FLASHC header file are of the same vendor */
#if (FLS_VENDOR_ID_CFG_C != ESYS_FLASHC_VENDOR_ID)
    #error "Fls_PBcfg.c and Reg_eSys_FLASHC.h have different vendor ids"
#endif
/* Check if current file and Reg_eSys_FLASHC header file are of the same Autosar version */
#if ((FLS_AR_RELEASE_MAJOR_VERSION_CFG_C    != ESYS_FLASHC_AR_RELEASE_MAJOR_VERSION) || \
     (FLS_AR_RELEASE_MINOR_VERSION_CFG_C    != ESYS_FLASHC_AR_RELEASE_MINOR_VERSION) || \
     (FLS_AR_RELEASE_REVISION_VERSION_CFG_C != ESYS_FLASHC_AR_RELEASE_REVISION_VERSION) \
    )
    #error "AutoSar Version Numbers of Fls_PBcfg.c and Reg_eSys_FLASHC.h are different"
#endif
/* Check if current file and Reg_eSys_FLASHC header file are of the same Software version */
#if ((FLS_SW_MAJOR_VERSION_CFG_C != ESYS_FLASHC_SW_MAJOR_VERSION) || \
     (FLS_SW_MINOR_VERSION_CFG_C != ESYS_FLASHC_SW_MINOR_VERSION) || \
     (FLS_SW_PATCH_VERSION_CFG_C != ESYS_FLASHC_SW_PATCH_VERSION) \
    )
    #error "Software Version Numbers of Fls_PBcfg.c and Reg_eSys_FLASHC.h are different"
#endif


/*==================================================================================================
                                     FUNCTION PROTOTYPES
==================================================================================================*/

#define FLS_START_SEC_CODE_AC
/* 
* @violates @ref fls_pbcfg_c_REF_1 Only preprocessor statements
* and comments before '#include'
*/
#include "Fls_MemMap.h"

#ifdef _LINARO_C_S32K1xx_ 
#if (FLS_HW_OPERATION_ABORT_SUPPORTED == STD_ON)
#if (FLS_TIMEOUT_HANDLING == STD_ON)
/* @violates @ref fls_pbcfg_c_REF_4 Object/function previously declared */
extern void Fls_Flash_AccessCode( CONST(uint32, AUTOMATIC) u32RegBaseAddr, P2FUNC(void, FLS_CODE, CallBack)( void ), P2VAR(uint32, AUTOMATIC, FLS_CODE) pTimerCounterAC, P2VAR(uint32, AUTOMATIC, FLS_CODE) pTimerCounterAbort ) __attribute__ ((section (".acfls_code_rom")));
#else
/* @violates @ref fls_pbcfg_c_REF_4 Object/function previously declared */
extern void Fls_Flash_AccessCode( CONST(uint32, AUTOMATIC) u32RegBaseAddr, P2FUNC(void, FLS_CODE, CallBack)( void ) ) __attribute__ ((section (".acfls_code_rom")));
#endif /* FLS_TIMEOUT_HANDLING == STD_ON */
#else   /* FLS_HW_OPERATION_ABORT_SUPPORTED == STD_OFF */
#if (FLS_TIMEOUT_HANDLING == STD_ON)
/* @violates @ref fls_pbcfg_c_REF_4 Object/function previously declared */
extern void Fls_Flash_AccessCode( CONST(uint32, AUTOMATIC) u32RegBaseAddr, P2FUNC(void, FLS_CODE, CallBack)( void ), P2VAR(uint32, AUTOMATIC, FLS_CODE) pTimerCounterAC ) __attribute__ ((section (".acfls_code_rom")));
#else
/* @violates @ref fls_pbcfg_c_REF_4 Object/function previously declared */
extern void Fls_Flash_AccessCode( CONST(uint32, AUTOMATIC) u32RegBaseAddr, P2FUNC(void, FLS_CODE, CallBack)( void ) ) __attribute__ ((section (".acfls_code_rom")));
#endif /* FLS_TIMEOUT_HANDLING == STD_ON */
#endif  /* FLS_HW_OPERATION_ABORT_SUPPORTED == STD_ON */
#else
#if (FLS_HW_OPERATION_ABORT_SUPPORTED == STD_ON)
#if (FLS_TIMEOUT_HANDLING == STD_ON)
/* @violates @ref fls_pbcfg_c_REF_4 Object/function previously declared */
extern void Fls_Flash_AccessCode(CONST(uint32, AUTOMATIC) u32RegBaseAddr, P2FUNC(void, FLS_CODE, CallBack)( void ), P2VAR(uint32, AUTOMATIC, FLS_CODE) pTimerCounterAC, P2VAR(uint32, AUTOMATIC, FLS_CODE) pTimerCounterAbort );
#else
/* @violates @ref fls_pbcfg_c_REF_4 Object/function previously declared */
extern void Fls_Flash_AccessCode( CONST(uint32, AUTOMATIC) u32RegBaseAddr, P2FUNC(void, FLS_CODE, CallBack)( void ) );
#endif /* FLS_TIMEOUT_HANDLING == STD_ON */
#else   /* FLS_HW_OPERATION_ABORT_SUPPORTED == STD_OFF */
#if (FLS_TIMEOUT_HANDLING == STD_ON)
/* @violates @ref fls_pbcfg_c_REF_4 Object/function previously declared */
extern void Fls_Flash_AccessCode(CONST(uint32, AUTOMATIC) u32RegBaseAddr, P2FUNC(void, FLS_CODE, CallBack)( void ), P2VAR(uint32, AUTOMATIC, FLS_CODE) pTimerCounterAC );
#else
/* @violates @ref fls_pbcfg_c_REF_4 Object/function previously declared */
extern void Fls_Flash_AccessCode( CONST(uint32, AUTOMATIC) u32RegBaseAddr, P2FUNC(void, FLS_CODE, CallBack)( void ) );
#endif /* FLS_TIMEOUT_HANDLING == STD_ON */
#endif  /* FLS_HW_OPERATION_ABORT_SUPPORTED == STD_ON */
#endif /* #ifdef _LINARO_C_S32K1xx_ */

#define FLS_STOP_SEC_CODE_AC
/* 
* @violates @ref fls_pbcfg_c_REF_1 Only preprocessor statements
* and comments before '#include'
*/
#include "Fls_MemMap.h"

/*==================================================================================================
                                           CONSTANTS
==================================================================================================*/


                                                                                                                                                                            

        
            
                



#define FLS_START_SEC_CONFIG_DATA_8
/* 
* @violates @ref fls_pbcfg_c_REF_1 Only preprocessor statements
* and comments before '#include'
*/
#include "Fls_MemMap.h"
/* aFlsSectorFlags[] (FlsConfigSet) */
static CONST(uint8, FLS_CONST) FlsConfigSet_aFlsSectorFlags[128] =
{
    0U, /* (FlsSector_0) */
    0U, /* (FlsSector_1) */
    0U, /* (FlsSector_2) */
    0U, /* (FlsSector_3) */
    0U, /* (FlsSector_4) */
    0U, /* (FlsSector_5) */
    0U, /* (FlsSector_6) */
    0U, /* (FlsSector_7) */
    0U, /* (FlsSector_8) */
    0U, /* (FlsSector_9) */
    0U, /* (FlsSector_10) */
    0U, /* (FlsSector_11) */
    0U, /* (FlsSector_12) */
    0U, /* (FlsSector_13) */
    0U, /* (FlsSector_14) */
    0U, /* (FlsSector_15) */
    0U, /* (FlsSector_16) */
    0U, /* (FlsSector_17) */
    0U, /* (FlsSector_18) */
    0U, /* (FlsSector_19) */
    0U, /* (FlsSector_20) */
    0U, /* (FlsSector_21) */
    0U, /* (FlsSector_22) */
    0U, /* (FlsSector_23) */
    0U, /* (FlsSector_24) */
    0U, /* (FlsSector_25) */
    0U, /* (FlsSector_26) */
    0U, /* (FlsSector_27) */
    0U, /* (FlsSector_28) */
    0U, /* (FlsSector_29) */
    0U, /* (FlsSector_30) */
    0U, /* (FlsSector_31) */
    0U, /* (FlsSector_32) */
    0U, /* (FlsSector_33) */
    0U, /* (FlsSector_34) */
    0U, /* (FlsSector_35) */
    0U, /* (FlsSector_36) */
    0U, /* (FlsSector_37) */
    0U, /* (FlsSector_38) */
    0U, /* (FlsSector_39) */
    0U, /* (FlsSector_40) */
    0U, /* (FlsSector_41) */
    0U, /* (FlsSector_42) */
    0U, /* (FlsSector_43) */
    0U, /* (FlsSector_44) */
    0U, /* (FlsSector_45) */
    0U, /* (FlsSector_46) */
    0U, /* (FlsSector_47) */
    0U, /* (FlsSector_48) */
    0U, /* (FlsSector_49) */
    0U, /* (FlsSector_50) */
    0U, /* (FlsSector_51) */
    0U, /* (FlsSector_52) */
    0U, /* (FlsSector_53) */
    0U, /* (FlsSector_54) */
    0U, /* (FlsSector_55) */
    0U, /* (FlsSector_56) */
    0U, /* (FlsSector_57) */
    0U, /* (FlsSector_58) */
    0U, /* (FlsSector_59) */
    0U, /* (FlsSector_60) */
    0U, /* (FlsSector_61) */
    0U, /* (FlsSector_62) */
    0U, /* (FlsSector_63) */
    0U, /* (FlsSector_64) */
    0U, /* (FlsSector_65) */
    0U, /* (FlsSector_66) */
    0U, /* (FlsSector_67) */
    0U, /* (FlsSector_68) */
    0U, /* (FlsSector_69) */
    0U, /* (FlsSector_70) */
    0U, /* (FlsSector_71) */
    0U, /* (FlsSector_72) */
    0U, /* (FlsSector_73) */
    0U, /* (FlsSector_74) */
    0U, /* (FlsSector_75) */
    0U, /* (FlsSector_76) */
    0U, /* (FlsSector_77) */
    0U, /* (FlsSector_78) */
    0U, /* (FlsSector_79) */
    0U, /* (FlsSector_80) */
    0U, /* (FlsSector_81) */
    0U, /* (FlsSector_82) */
    0U, /* (FlsSector_83) */
    0U, /* (FlsSector_84) */
    0U, /* (FlsSector_85) */
    0U, /* (FlsSector_86) */
    0U, /* (FlsSector_87) */
    0U, /* (FlsSector_88) */
    0U, /* (FlsSector_89) */
    0U, /* (FlsSector_90) */
    0U, /* (FlsSector_91) */
    0U, /* (FlsSector_92) */
    0U, /* (FlsSector_93) */
    0U, /* (FlsSector_94) */
    0U, /* (FlsSector_95) */
    0U, /* (FlsSector_96) */
    0U, /* (FlsSector_97) */
    0U, /* (FlsSector_98) */
    0U, /* (FlsSector_99) */
    0U, /* (FlsSector_100) */
    0U, /* (FlsSector_101) */
    0U, /* (FlsSector_102) */
    0U, /* (FlsSector_103) */
    0U, /* (FlsSector_104) */
    0U, /* (FlsSector_105) */
    0U, /* (FlsSector_106) */
    0U, /* (FlsSector_107) */
    0U, /* (FlsSector_108) */
    0U, /* (FlsSector_109) */
    0U, /* (FlsSector_110) */
    0U, /* (FlsSector_111) */
    0U, /* (FlsSector_112) */
    0U, /* (FlsSector_113) */
    0U, /* (FlsSector_114) */
    0U, /* (FlsSector_115) */
    0U, /* (FlsSector_116) */
    0U, /* (FlsSector_117) */
    0U, /* (FlsSector_118) */
    0U, /* (FlsSector_119) */
    0U, /* (FlsSector_120) */
    0U, /* (FlsSector_121) */
    0U, /* (FlsSector_122) */
    0U, /* (FlsSector_123) */
    0U, /* (FlsSector_124) */
    0U, /* (FlsSector_125) */
    0U, /* (FlsSector_126) */
    0U /* (FlsSector_127) */
};
/* aFlsSectorUnlock[] (FlsConfigSet) */
static CONST(uint8, FLS_CONST) FlsConfigSet_aFlsSectorUnlock[128] =
{
    1U, /* (FlsSector_0) */
    1U, /* (FlsSector_1) */
    1U, /* (FlsSector_2) */
    1U, /* (FlsSector_3) */
    1U, /* (FlsSector_4) */
    1U, /* (FlsSector_5) */
    1U, /* (FlsSector_6) */
    1U, /* (FlsSector_7) */
    1U, /* (FlsSector_8) */
    1U, /* (FlsSector_9) */
    1U, /* (FlsSector_10) */
    1U, /* (FlsSector_11) */
    1U, /* (FlsSector_12) */
    1U, /* (FlsSector_13) */
    1U, /* (FlsSector_14) */
    1U, /* (FlsSector_15) */
    1U, /* (FlsSector_16) */
    1U, /* (FlsSector_17) */
    1U, /* (FlsSector_18) */
    1U, /* (FlsSector_19) */
    1U, /* (FlsSector_20) */
    1U, /* (FlsSector_21) */
    1U, /* (FlsSector_22) */
    1U, /* (FlsSector_23) */
    1U, /* (FlsSector_24) */
    1U, /* (FlsSector_25) */
    1U, /* (FlsSector_26) */
    1U, /* (FlsSector_27) */
    1U, /* (FlsSector_28) */
    1U, /* (FlsSector_29) */
    1U, /* (FlsSector_30) */
    1U, /* (FlsSector_31) */
    1U, /* (FlsSector_32) */
    1U, /* (FlsSector_33) */
    1U, /* (FlsSector_34) */
    1U, /* (FlsSector_35) */
    1U, /* (FlsSector_36) */
    1U, /* (FlsSector_37) */
    1U, /* (FlsSector_38) */
    1U, /* (FlsSector_39) */
    1U, /* (FlsSector_40) */
    1U, /* (FlsSector_41) */
    1U, /* (FlsSector_42) */
    1U, /* (FlsSector_43) */
    1U, /* (FlsSector_44) */
    1U, /* (FlsSector_45) */
    1U, /* (FlsSector_46) */
    1U, /* (FlsSector_47) */
    1U, /* (FlsSector_48) */
    1U, /* (FlsSector_49) */
    1U, /* (FlsSector_50) */
    1U, /* (FlsSector_51) */
    1U, /* (FlsSector_52) */
    1U, /* (FlsSector_53) */
    1U, /* (FlsSector_54) */
    1U, /* (FlsSector_55) */
    1U, /* (FlsSector_56) */
    1U, /* (FlsSector_57) */
    1U, /* (FlsSector_58) */
    1U, /* (FlsSector_59) */
    1U, /* (FlsSector_60) */
    1U, /* (FlsSector_61) */
    1U, /* (FlsSector_62) */
    1U, /* (FlsSector_63) */
    1U, /* (FlsSector_64) */
    1U, /* (FlsSector_65) */
    1U, /* (FlsSector_66) */
    1U, /* (FlsSector_67) */
    1U, /* (FlsSector_68) */
    1U, /* (FlsSector_69) */
    1U, /* (FlsSector_70) */
    1U, /* (FlsSector_71) */
    1U, /* (FlsSector_72) */
    1U, /* (FlsSector_73) */
    1U, /* (FlsSector_74) */
    1U, /* (FlsSector_75) */
    1U, /* (FlsSector_76) */
    1U, /* (FlsSector_77) */
    1U, /* (FlsSector_78) */
    1U, /* (FlsSector_79) */
    1U, /* (FlsSector_80) */
    1U, /* (FlsSector_81) */
    1U, /* (FlsSector_82) */
    1U, /* (FlsSector_83) */
    1U, /* (FlsSector_84) */
    1U, /* (FlsSector_85) */
    1U, /* (FlsSector_86) */
    1U, /* (FlsSector_87) */
    1U, /* (FlsSector_88) */
    1U, /* (FlsSector_89) */
    1U, /* (FlsSector_90) */
    1U, /* (FlsSector_91) */
    1U, /* (FlsSector_92) */
    1U, /* (FlsSector_93) */
    1U, /* (FlsSector_94) */
    1U, /* (FlsSector_95) */
    1U, /* (FlsSector_96) */
    1U, /* (FlsSector_97) */
    1U, /* (FlsSector_98) */
    1U, /* (FlsSector_99) */
    1U, /* (FlsSector_100) */
    1U, /* (FlsSector_101) */
    1U, /* (FlsSector_102) */
    1U, /* (FlsSector_103) */
    1U, /* (FlsSector_104) */
    1U, /* (FlsSector_105) */
    1U, /* (FlsSector_106) */
    1U, /* (FlsSector_107) */
    1U, /* (FlsSector_108) */
    1U, /* (FlsSector_109) */
    1U, /* (FlsSector_110) */
    1U, /* (FlsSector_111) */
    1U, /* (FlsSector_112) */
    1U, /* (FlsSector_113) */
    1U, /* (FlsSector_114) */
    1U, /* (FlsSector_115) */
    1U, /* (FlsSector_116) */
    1U, /* (FlsSector_117) */
    1U, /* (FlsSector_118) */
    1U, /* (FlsSector_119) */
    1U, /* (FlsSector_120) */
    1U, /* (FlsSector_121) */
    1U, /* (FlsSector_122) */
    1U, /* (FlsSector_123) */
    1U, /* (FlsSector_124) */
    1U, /* (FlsSector_125) */
    1U, /* (FlsSector_126) */
    1U /* (FlsSector_127) */
};
#define FLS_STOP_SEC_CONFIG_DATA_8
/* 
* @violates @ref fls_pbcfg_c_REF_1 Only preprocessor statements
* and comments before '#include'
*/
#include "Fls_MemMap.h"

#define FLS_START_SEC_CONFIG_DATA_UNSPECIFIED
/* 
* @violates @ref fls_pbcfg_c_REF_1 Only preprocessor statements
* and comments before '#include'
*/
#include "Fls_MemMap.h"
/* aFlsSectorEndAddr[] (FlsConfigSet) */
static CONST(Fls_AddressType, FLS_CONST) FlsConfigSet_aFlsSectorEndAddr[128] =
{
    (Fls_AddressType)4095U, /* FlsSectorEndAddr (FlsSector_0)*/
    (Fls_AddressType)8191U, /* FlsSectorEndAddr (FlsSector_1)*/
    (Fls_AddressType)12287U, /* FlsSectorEndAddr (FlsSector_2)*/
    (Fls_AddressType)16383U, /* FlsSectorEndAddr (FlsSector_3)*/
    (Fls_AddressType)20479U, /* FlsSectorEndAddr (FlsSector_4)*/
    (Fls_AddressType)24575U, /* FlsSectorEndAddr (FlsSector_5)*/
    (Fls_AddressType)28671U, /* FlsSectorEndAddr (FlsSector_6)*/
    (Fls_AddressType)32767U, /* FlsSectorEndAddr (FlsSector_7)*/
    (Fls_AddressType)36863U, /* FlsSectorEndAddr (FlsSector_8)*/
    (Fls_AddressType)40959U, /* FlsSectorEndAddr (FlsSector_9)*/
    (Fls_AddressType)45055U, /* FlsSectorEndAddr (FlsSector_10)*/
    (Fls_AddressType)49151U, /* FlsSectorEndAddr (FlsSector_11)*/
    (Fls_AddressType)53247U, /* FlsSectorEndAddr (FlsSector_12)*/
    (Fls_AddressType)57343U, /* FlsSectorEndAddr (FlsSector_13)*/
    (Fls_AddressType)61439U, /* FlsSectorEndAddr (FlsSector_14)*/
    (Fls_AddressType)65535U, /* FlsSectorEndAddr (FlsSector_15)*/
    (Fls_AddressType)69631U, /* FlsSectorEndAddr (FlsSector_16)*/
    (Fls_AddressType)73727U, /* FlsSectorEndAddr (FlsSector_17)*/
    (Fls_AddressType)77823U, /* FlsSectorEndAddr (FlsSector_18)*/
    (Fls_AddressType)81919U, /* FlsSectorEndAddr (FlsSector_19)*/
    (Fls_AddressType)86015U, /* FlsSectorEndAddr (FlsSector_20)*/
    (Fls_AddressType)90111U, /* FlsSectorEndAddr (FlsSector_21)*/
    (Fls_AddressType)94207U, /* FlsSectorEndAddr (FlsSector_22)*/
    (Fls_AddressType)98303U, /* FlsSectorEndAddr (FlsSector_23)*/
    (Fls_AddressType)102399U, /* FlsSectorEndAddr (FlsSector_24)*/
    (Fls_AddressType)106495U, /* FlsSectorEndAddr (FlsSector_25)*/
    (Fls_AddressType)110591U, /* FlsSectorEndAddr (FlsSector_26)*/
    (Fls_AddressType)114687U, /* FlsSectorEndAddr (FlsSector_27)*/
    (Fls_AddressType)118783U, /* FlsSectorEndAddr (FlsSector_28)*/
    (Fls_AddressType)122879U, /* FlsSectorEndAddr (FlsSector_29)*/
    (Fls_AddressType)126975U, /* FlsSectorEndAddr (FlsSector_30)*/
    (Fls_AddressType)131071U, /* FlsSectorEndAddr (FlsSector_31)*/
    (Fls_AddressType)135167U, /* FlsSectorEndAddr (FlsSector_32)*/
    (Fls_AddressType)139263U, /* FlsSectorEndAddr (FlsSector_33)*/
    (Fls_AddressType)143359U, /* FlsSectorEndAddr (FlsSector_34)*/
    (Fls_AddressType)147455U, /* FlsSectorEndAddr (FlsSector_35)*/
    (Fls_AddressType)151551U, /* FlsSectorEndAddr (FlsSector_36)*/
    (Fls_AddressType)155647U, /* FlsSectorEndAddr (FlsSector_37)*/
    (Fls_AddressType)159743U, /* FlsSectorEndAddr (FlsSector_38)*/
    (Fls_AddressType)163839U, /* FlsSectorEndAddr (FlsSector_39)*/
    (Fls_AddressType)167935U, /* FlsSectorEndAddr (FlsSector_40)*/
    (Fls_AddressType)172031U, /* FlsSectorEndAddr (FlsSector_41)*/
    (Fls_AddressType)176127U, /* FlsSectorEndAddr (FlsSector_42)*/
    (Fls_AddressType)180223U, /* FlsSectorEndAddr (FlsSector_43)*/
    (Fls_AddressType)184319U, /* FlsSectorEndAddr (FlsSector_44)*/
    (Fls_AddressType)188415U, /* FlsSectorEndAddr (FlsSector_45)*/
    (Fls_AddressType)192511U, /* FlsSectorEndAddr (FlsSector_46)*/
    (Fls_AddressType)196607U, /* FlsSectorEndAddr (FlsSector_47)*/
    (Fls_AddressType)200703U, /* FlsSectorEndAddr (FlsSector_48)*/
    (Fls_AddressType)204799U, /* FlsSectorEndAddr (FlsSector_49)*/
    (Fls_AddressType)208895U, /* FlsSectorEndAddr (FlsSector_50)*/
    (Fls_AddressType)212991U, /* FlsSectorEndAddr (FlsSector_51)*/
    (Fls_AddressType)217087U, /* FlsSectorEndAddr (FlsSector_52)*/
    (Fls_AddressType)221183U, /* FlsSectorEndAddr (FlsSector_53)*/
    (Fls_AddressType)225279U, /* FlsSectorEndAddr (FlsSector_54)*/
    (Fls_AddressType)229375U, /* FlsSectorEndAddr (FlsSector_55)*/
    (Fls_AddressType)233471U, /* FlsSectorEndAddr (FlsSector_56)*/
    (Fls_AddressType)237567U, /* FlsSectorEndAddr (FlsSector_57)*/
    (Fls_AddressType)241663U, /* FlsSectorEndAddr (FlsSector_58)*/
    (Fls_AddressType)245759U, /* FlsSectorEndAddr (FlsSector_59)*/
    (Fls_AddressType)249855U, /* FlsSectorEndAddr (FlsSector_60)*/
    (Fls_AddressType)253951U, /* FlsSectorEndAddr (FlsSector_61)*/
    (Fls_AddressType)258047U, /* FlsSectorEndAddr (FlsSector_62)*/
    (Fls_AddressType)262143U, /* FlsSectorEndAddr (FlsSector_63)*/
    (Fls_AddressType)266239U, /* FlsSectorEndAddr (FlsSector_64)*/
    (Fls_AddressType)270335U, /* FlsSectorEndAddr (FlsSector_65)*/
    (Fls_AddressType)274431U, /* FlsSectorEndAddr (FlsSector_66)*/
    (Fls_AddressType)278527U, /* FlsSectorEndAddr (FlsSector_67)*/
    (Fls_AddressType)282623U, /* FlsSectorEndAddr (FlsSector_68)*/
    (Fls_AddressType)286719U, /* FlsSectorEndAddr (FlsSector_69)*/
    (Fls_AddressType)290815U, /* FlsSectorEndAddr (FlsSector_70)*/
    (Fls_AddressType)294911U, /* FlsSectorEndAddr (FlsSector_71)*/
    (Fls_AddressType)299007U, /* FlsSectorEndAddr (FlsSector_72)*/
    (Fls_AddressType)303103U, /* FlsSectorEndAddr (FlsSector_73)*/
    (Fls_AddressType)307199U, /* FlsSectorEndAddr (FlsSector_74)*/
    (Fls_AddressType)311295U, /* FlsSectorEndAddr (FlsSector_75)*/
    (Fls_AddressType)315391U, /* FlsSectorEndAddr (FlsSector_76)*/
    (Fls_AddressType)319487U, /* FlsSectorEndAddr (FlsSector_77)*/
    (Fls_AddressType)323583U, /* FlsSectorEndAddr (FlsSector_78)*/
    (Fls_AddressType)327679U, /* FlsSectorEndAddr (FlsSector_79)*/
    (Fls_AddressType)331775U, /* FlsSectorEndAddr (FlsSector_80)*/
    (Fls_AddressType)335871U, /* FlsSectorEndAddr (FlsSector_81)*/
    (Fls_AddressType)339967U, /* FlsSectorEndAddr (FlsSector_82)*/
    (Fls_AddressType)344063U, /* FlsSectorEndAddr (FlsSector_83)*/
    (Fls_AddressType)348159U, /* FlsSectorEndAddr (FlsSector_84)*/
    (Fls_AddressType)352255U, /* FlsSectorEndAddr (FlsSector_85)*/
    (Fls_AddressType)356351U, /* FlsSectorEndAddr (FlsSector_86)*/
    (Fls_AddressType)360447U, /* FlsSectorEndAddr (FlsSector_87)*/
    (Fls_AddressType)364543U, /* FlsSectorEndAddr (FlsSector_88)*/
    (Fls_AddressType)368639U, /* FlsSectorEndAddr (FlsSector_89)*/
    (Fls_AddressType)372735U, /* FlsSectorEndAddr (FlsSector_90)*/
    (Fls_AddressType)376831U, /* FlsSectorEndAddr (FlsSector_91)*/
    (Fls_AddressType)380927U, /* FlsSectorEndAddr (FlsSector_92)*/
    (Fls_AddressType)385023U, /* FlsSectorEndAddr (FlsSector_93)*/
    (Fls_AddressType)389119U, /* FlsSectorEndAddr (FlsSector_94)*/
    (Fls_AddressType)393215U, /* FlsSectorEndAddr (FlsSector_95)*/
    (Fls_AddressType)397311U, /* FlsSectorEndAddr (FlsSector_96)*/
    (Fls_AddressType)401407U, /* FlsSectorEndAddr (FlsSector_97)*/
    (Fls_AddressType)405503U, /* FlsSectorEndAddr (FlsSector_98)*/
    (Fls_AddressType)409599U, /* FlsSectorEndAddr (FlsSector_99)*/
    (Fls_AddressType)413695U, /* FlsSectorEndAddr (FlsSector_100)*/
    (Fls_AddressType)417791U, /* FlsSectorEndAddr (FlsSector_101)*/
    (Fls_AddressType)421887U, /* FlsSectorEndAddr (FlsSector_102)*/
    (Fls_AddressType)425983U, /* FlsSectorEndAddr (FlsSector_103)*/
    (Fls_AddressType)430079U, /* FlsSectorEndAddr (FlsSector_104)*/
    (Fls_AddressType)434175U, /* FlsSectorEndAddr (FlsSector_105)*/
    (Fls_AddressType)438271U, /* FlsSectorEndAddr (FlsSector_106)*/
    (Fls_AddressType)442367U, /* FlsSectorEndAddr (FlsSector_107)*/
    (Fls_AddressType)446463U, /* FlsSectorEndAddr (FlsSector_108)*/
    (Fls_AddressType)450559U, /* FlsSectorEndAddr (FlsSector_109)*/
    (Fls_AddressType)454655U, /* FlsSectorEndAddr (FlsSector_110)*/
    (Fls_AddressType)458751U, /* FlsSectorEndAddr (FlsSector_111)*/
    (Fls_AddressType)462847U, /* FlsSectorEndAddr (FlsSector_112)*/
    (Fls_AddressType)466943U, /* FlsSectorEndAddr (FlsSector_113)*/
    (Fls_AddressType)471039U, /* FlsSectorEndAddr (FlsSector_114)*/
    (Fls_AddressType)475135U, /* FlsSectorEndAddr (FlsSector_115)*/
    (Fls_AddressType)479231U, /* FlsSectorEndAddr (FlsSector_116)*/
    (Fls_AddressType)483327U, /* FlsSectorEndAddr (FlsSector_117)*/
    (Fls_AddressType)487423U, /* FlsSectorEndAddr (FlsSector_118)*/
    (Fls_AddressType)491519U, /* FlsSectorEndAddr (FlsSector_119)*/
    (Fls_AddressType)495615U, /* FlsSectorEndAddr (FlsSector_120)*/
    (Fls_AddressType)499711U, /* FlsSectorEndAddr (FlsSector_121)*/
    (Fls_AddressType)503807U, /* FlsSectorEndAddr (FlsSector_122)*/
    (Fls_AddressType)507903U, /* FlsSectorEndAddr (FlsSector_123)*/
    (Fls_AddressType)511999U, /* FlsSectorEndAddr (FlsSector_124)*/
    (Fls_AddressType)516095U, /* FlsSectorEndAddr (FlsSector_125)*/
    (Fls_AddressType)520191U, /* FlsSectorEndAddr (FlsSector_126)*/
    (Fls_AddressType)524287U /* FlsSectorEndAddr (FlsSector_127)*/
};

/* aFlsSectorSize[] (FlsConfigSet) */
static CONST(Fls_AddressType, FLS_CONST) FlsConfigSet_aFlsSectorSize[128] =
{
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_0)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_1)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_2)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_3)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_4)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_5)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_6)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_7)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_8)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_9)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_10)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_11)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_12)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_13)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_14)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_15)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_16)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_17)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_18)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_19)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_20)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_21)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_22)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_23)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_24)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_25)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_26)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_27)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_28)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_29)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_30)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_31)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_32)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_33)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_34)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_35)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_36)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_37)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_38)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_39)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_40)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_41)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_42)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_43)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_44)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_45)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_46)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_47)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_48)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_49)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_50)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_51)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_52)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_53)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_54)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_55)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_56)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_57)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_58)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_59)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_60)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_61)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_62)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_63)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_64)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_65)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_66)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_67)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_68)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_69)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_70)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_71)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_72)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_73)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_74)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_75)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_76)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_77)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_78)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_79)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_80)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_81)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_82)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_83)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_84)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_85)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_86)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_87)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_88)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_89)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_90)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_91)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_92)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_93)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_94)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_95)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_96)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_97)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_98)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_99)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_100)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_101)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_102)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_103)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_104)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_105)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_106)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_107)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_108)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_109)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_110)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_111)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_112)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_113)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_114)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_115)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_116)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_117)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_118)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_119)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_120)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_121)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_122)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_123)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_124)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_125)*/
    (Fls_AddressType)4096U, /* FlsSectorSize (FlsSector_126)*/
    (Fls_AddressType)4096U /* FlsSectorSize (FlsSector_127)*/
};

/* FlsNumberOfSector[] (FlsConfigSet) */
static CONST(uint16, FLS_CONST) FlsConfigSet_aFlsNumberOfSector[128] =
{
    1U, /* FlsNumberOfSector (FlsSector_0)*/
    1U, /* FlsNumberOfSector (FlsSector_1)*/
    1U, /* FlsNumberOfSector (FlsSector_2)*/
    1U, /* FlsNumberOfSector (FlsSector_3)*/
    1U, /* FlsNumberOfSector (FlsSector_4)*/
    1U, /* FlsNumberOfSector (FlsSector_5)*/
    1U, /* FlsNumberOfSector (FlsSector_6)*/
    1U, /* FlsNumberOfSector (FlsSector_7)*/
    1U, /* FlsNumberOfSector (FlsSector_8)*/
    1U, /* FlsNumberOfSector (FlsSector_9)*/
    1U, /* FlsNumberOfSector (FlsSector_10)*/
    1U, /* FlsNumberOfSector (FlsSector_11)*/
    1U, /* FlsNumberOfSector (FlsSector_12)*/
    1U, /* FlsNumberOfSector (FlsSector_13)*/
    1U, /* FlsNumberOfSector (FlsSector_14)*/
    1U, /* FlsNumberOfSector (FlsSector_15)*/
    1U, /* FlsNumberOfSector (FlsSector_16)*/
    1U, /* FlsNumberOfSector (FlsSector_17)*/
    1U, /* FlsNumberOfSector (FlsSector_18)*/
    1U, /* FlsNumberOfSector (FlsSector_19)*/
    1U, /* FlsNumberOfSector (FlsSector_20)*/
    1U, /* FlsNumberOfSector (FlsSector_21)*/
    1U, /* FlsNumberOfSector (FlsSector_22)*/
    1U, /* FlsNumberOfSector (FlsSector_23)*/
    1U, /* FlsNumberOfSector (FlsSector_24)*/
    1U, /* FlsNumberOfSector (FlsSector_25)*/
    1U, /* FlsNumberOfSector (FlsSector_26)*/
    1U, /* FlsNumberOfSector (FlsSector_27)*/
    1U, /* FlsNumberOfSector (FlsSector_28)*/
    1U, /* FlsNumberOfSector (FlsSector_29)*/
    1U, /* FlsNumberOfSector (FlsSector_30)*/
    1U, /* FlsNumberOfSector (FlsSector_31)*/
    1U, /* FlsNumberOfSector (FlsSector_32)*/
    1U, /* FlsNumberOfSector (FlsSector_33)*/
    1U, /* FlsNumberOfSector (FlsSector_34)*/
    1U, /* FlsNumberOfSector (FlsSector_35)*/
    1U, /* FlsNumberOfSector (FlsSector_36)*/
    1U, /* FlsNumberOfSector (FlsSector_37)*/
    1U, /* FlsNumberOfSector (FlsSector_38)*/
    1U, /* FlsNumberOfSector (FlsSector_39)*/
    1U, /* FlsNumberOfSector (FlsSector_40)*/
    1U, /* FlsNumberOfSector (FlsSector_41)*/
    1U, /* FlsNumberOfSector (FlsSector_42)*/
    1U, /* FlsNumberOfSector (FlsSector_43)*/
    1U, /* FlsNumberOfSector (FlsSector_44)*/
    1U, /* FlsNumberOfSector (FlsSector_45)*/
    1U, /* FlsNumberOfSector (FlsSector_46)*/
    1U, /* FlsNumberOfSector (FlsSector_47)*/
    1U, /* FlsNumberOfSector (FlsSector_48)*/
    1U, /* FlsNumberOfSector (FlsSector_49)*/
    1U, /* FlsNumberOfSector (FlsSector_50)*/
    1U, /* FlsNumberOfSector (FlsSector_51)*/
    1U, /* FlsNumberOfSector (FlsSector_52)*/
    1U, /* FlsNumberOfSector (FlsSector_53)*/
    1U, /* FlsNumberOfSector (FlsSector_54)*/
    1U, /* FlsNumberOfSector (FlsSector_55)*/
    1U, /* FlsNumberOfSector (FlsSector_56)*/
    1U, /* FlsNumberOfSector (FlsSector_57)*/
    1U, /* FlsNumberOfSector (FlsSector_58)*/
    1U, /* FlsNumberOfSector (FlsSector_59)*/
    1U, /* FlsNumberOfSector (FlsSector_60)*/
    1U, /* FlsNumberOfSector (FlsSector_61)*/
    1U, /* FlsNumberOfSector (FlsSector_62)*/
    1U, /* FlsNumberOfSector (FlsSector_63)*/
    1U, /* FlsNumberOfSector (FlsSector_64)*/
    1U, /* FlsNumberOfSector (FlsSector_65)*/
    1U, /* FlsNumberOfSector (FlsSector_66)*/
    1U, /* FlsNumberOfSector (FlsSector_67)*/
    1U, /* FlsNumberOfSector (FlsSector_68)*/
    1U, /* FlsNumberOfSector (FlsSector_69)*/
    1U, /* FlsNumberOfSector (FlsSector_70)*/
    1U, /* FlsNumberOfSector (FlsSector_71)*/
    1U, /* FlsNumberOfSector (FlsSector_72)*/
    1U, /* FlsNumberOfSector (FlsSector_73)*/
    1U, /* FlsNumberOfSector (FlsSector_74)*/
    1U, /* FlsNumberOfSector (FlsSector_75)*/
    1U, /* FlsNumberOfSector (FlsSector_76)*/
    1U, /* FlsNumberOfSector (FlsSector_77)*/
    1U, /* FlsNumberOfSector (FlsSector_78)*/
    1U, /* FlsNumberOfSector (FlsSector_79)*/
    1U, /* FlsNumberOfSector (FlsSector_80)*/
    1U, /* FlsNumberOfSector (FlsSector_81)*/
    1U, /* FlsNumberOfSector (FlsSector_82)*/
    1U, /* FlsNumberOfSector (FlsSector_83)*/
    1U, /* FlsNumberOfSector (FlsSector_84)*/
    1U, /* FlsNumberOfSector (FlsSector_85)*/
    1U, /* FlsNumberOfSector (FlsSector_86)*/
    1U, /* FlsNumberOfSector (FlsSector_87)*/
    1U, /* FlsNumberOfSector (FlsSector_88)*/
    1U, /* FlsNumberOfSector (FlsSector_89)*/
    1U, /* FlsNumberOfSector (FlsSector_90)*/
    1U, /* FlsNumberOfSector (FlsSector_91)*/
    1U, /* FlsNumberOfSector (FlsSector_92)*/
    1U, /* FlsNumberOfSector (FlsSector_93)*/
    1U, /* FlsNumberOfSector (FlsSector_94)*/
    1U, /* FlsNumberOfSector (FlsSector_95)*/
    1U, /* FlsNumberOfSector (FlsSector_96)*/
    1U, /* FlsNumberOfSector (FlsSector_97)*/
    1U, /* FlsNumberOfSector (FlsSector_98)*/
    1U, /* FlsNumberOfSector (FlsSector_99)*/
    1U, /* FlsNumberOfSector (FlsSector_100)*/
    1U, /* FlsNumberOfSector (FlsSector_101)*/
    1U, /* FlsNumberOfSector (FlsSector_102)*/
    1U, /* FlsNumberOfSector (FlsSector_103)*/
    1U, /* FlsNumberOfSector (FlsSector_104)*/
    1U, /* FlsNumberOfSector (FlsSector_105)*/
    1U, /* FlsNumberOfSector (FlsSector_106)*/
    1U, /* FlsNumberOfSector (FlsSector_107)*/
    1U, /* FlsNumberOfSector (FlsSector_108)*/
    1U, /* FlsNumberOfSector (FlsSector_109)*/
    1U, /* FlsNumberOfSector (FlsSector_110)*/
    1U, /* FlsNumberOfSector (FlsSector_111)*/
    1U, /* FlsNumberOfSector (FlsSector_112)*/
    1U, /* FlsNumberOfSector (FlsSector_113)*/
    1U, /* FlsNumberOfSector (FlsSector_114)*/
    1U, /* FlsNumberOfSector (FlsSector_115)*/
    1U, /* FlsNumberOfSector (FlsSector_116)*/
    1U, /* FlsNumberOfSector (FlsSector_117)*/
    1U, /* FlsNumberOfSector (FlsSector_118)*/
    1U, /* FlsNumberOfSector (FlsSector_119)*/
    1U, /* FlsNumberOfSector (FlsSector_120)*/
    1U, /* FlsNumberOfSector (FlsSector_121)*/
    1U, /* FlsNumberOfSector (FlsSector_122)*/
    1U, /* FlsNumberOfSector (FlsSector_123)*/
    1U, /* FlsNumberOfSector (FlsSector_124)*/
    1U, /* FlsNumberOfSector (FlsSector_125)*/
    1U, /* FlsNumberOfSector (FlsSector_126)*/
    1U /* FlsNumberOfSector (FlsSector_127)*/
};

/* aFlsSectorStartAddr[] (FlsConfigSet) */
static CONST(Fls_AddressType, FLS_CONST) FlsConfigSet_aFlsSectorStartAddr[128] =
{
    (Fls_AddressType)0U, /* FlsSectorStartAddr (FlsSector_0)*/
    (Fls_AddressType)4096U, /* FlsSectorStartAddr (FlsSector_1)*/
    (Fls_AddressType)8192U, /* FlsSectorStartAddr (FlsSector_2)*/
    (Fls_AddressType)12288U, /* FlsSectorStartAddr (FlsSector_3)*/
    (Fls_AddressType)16384U, /* FlsSectorStartAddr (FlsSector_4)*/
    (Fls_AddressType)20480U, /* FlsSectorStartAddr (FlsSector_5)*/
    (Fls_AddressType)24576U, /* FlsSectorStartAddr (FlsSector_6)*/
    (Fls_AddressType)28672U, /* FlsSectorStartAddr (FlsSector_7)*/
    (Fls_AddressType)32768U, /* FlsSectorStartAddr (FlsSector_8)*/
    (Fls_AddressType)36864U, /* FlsSectorStartAddr (FlsSector_9)*/
    (Fls_AddressType)40960U, /* FlsSectorStartAddr (FlsSector_10)*/
    (Fls_AddressType)45056U, /* FlsSectorStartAddr (FlsSector_11)*/
    (Fls_AddressType)49152U, /* FlsSectorStartAddr (FlsSector_12)*/
    (Fls_AddressType)53248U, /* FlsSectorStartAddr (FlsSector_13)*/
    (Fls_AddressType)57344U, /* FlsSectorStartAddr (FlsSector_14)*/
    (Fls_AddressType)61440U, /* FlsSectorStartAddr (FlsSector_15)*/
    (Fls_AddressType)65536U, /* FlsSectorStartAddr (FlsSector_16)*/
    (Fls_AddressType)69632U, /* FlsSectorStartAddr (FlsSector_17)*/
    (Fls_AddressType)73728U, /* FlsSectorStartAddr (FlsSector_18)*/
    (Fls_AddressType)77824U, /* FlsSectorStartAddr (FlsSector_19)*/
    (Fls_AddressType)81920U, /* FlsSectorStartAddr (FlsSector_20)*/
    (Fls_AddressType)86016U, /* FlsSectorStartAddr (FlsSector_21)*/
    (Fls_AddressType)90112U, /* FlsSectorStartAddr (FlsSector_22)*/
    (Fls_AddressType)94208U, /* FlsSectorStartAddr (FlsSector_23)*/
    (Fls_AddressType)98304U, /* FlsSectorStartAddr (FlsSector_24)*/
    (Fls_AddressType)102400U, /* FlsSectorStartAddr (FlsSector_25)*/
    (Fls_AddressType)106496U, /* FlsSectorStartAddr (FlsSector_26)*/
    (Fls_AddressType)110592U, /* FlsSectorStartAddr (FlsSector_27)*/
    (Fls_AddressType)114688U, /* FlsSectorStartAddr (FlsSector_28)*/
    (Fls_AddressType)118784U, /* FlsSectorStartAddr (FlsSector_29)*/
    (Fls_AddressType)122880U, /* FlsSectorStartAddr (FlsSector_30)*/
    (Fls_AddressType)126976U, /* FlsSectorStartAddr (FlsSector_31)*/
    (Fls_AddressType)131072U, /* FlsSectorStartAddr (FlsSector_32)*/
    (Fls_AddressType)135168U, /* FlsSectorStartAddr (FlsSector_33)*/
    (Fls_AddressType)139264U, /* FlsSectorStartAddr (FlsSector_34)*/
    (Fls_AddressType)143360U, /* FlsSectorStartAddr (FlsSector_35)*/
    (Fls_AddressType)147456U, /* FlsSectorStartAddr (FlsSector_36)*/
    (Fls_AddressType)151552U, /* FlsSectorStartAddr (FlsSector_37)*/
    (Fls_AddressType)155648U, /* FlsSectorStartAddr (FlsSector_38)*/
    (Fls_AddressType)159744U, /* FlsSectorStartAddr (FlsSector_39)*/
    (Fls_AddressType)163840U, /* FlsSectorStartAddr (FlsSector_40)*/
    (Fls_AddressType)167936U, /* FlsSectorStartAddr (FlsSector_41)*/
    (Fls_AddressType)172032U, /* FlsSectorStartAddr (FlsSector_42)*/
    (Fls_AddressType)176128U, /* FlsSectorStartAddr (FlsSector_43)*/
    (Fls_AddressType)180224U, /* FlsSectorStartAddr (FlsSector_44)*/
    (Fls_AddressType)184320U, /* FlsSectorStartAddr (FlsSector_45)*/
    (Fls_AddressType)188416U, /* FlsSectorStartAddr (FlsSector_46)*/
    (Fls_AddressType)192512U, /* FlsSectorStartAddr (FlsSector_47)*/
    (Fls_AddressType)196608U, /* FlsSectorStartAddr (FlsSector_48)*/
    (Fls_AddressType)200704U, /* FlsSectorStartAddr (FlsSector_49)*/
    (Fls_AddressType)204800U, /* FlsSectorStartAddr (FlsSector_50)*/
    (Fls_AddressType)208896U, /* FlsSectorStartAddr (FlsSector_51)*/
    (Fls_AddressType)212992U, /* FlsSectorStartAddr (FlsSector_52)*/
    (Fls_AddressType)217088U, /* FlsSectorStartAddr (FlsSector_53)*/
    (Fls_AddressType)221184U, /* FlsSectorStartAddr (FlsSector_54)*/
    (Fls_AddressType)225280U, /* FlsSectorStartAddr (FlsSector_55)*/
    (Fls_AddressType)229376U, /* FlsSectorStartAddr (FlsSector_56)*/
    (Fls_AddressType)233472U, /* FlsSectorStartAddr (FlsSector_57)*/
    (Fls_AddressType)237568U, /* FlsSectorStartAddr (FlsSector_58)*/
    (Fls_AddressType)241664U, /* FlsSectorStartAddr (FlsSector_59)*/
    (Fls_AddressType)245760U, /* FlsSectorStartAddr (FlsSector_60)*/
    (Fls_AddressType)249856U, /* FlsSectorStartAddr (FlsSector_61)*/
    (Fls_AddressType)253952U, /* FlsSectorStartAddr (FlsSector_62)*/
    (Fls_AddressType)258048U, /* FlsSectorStartAddr (FlsSector_63)*/
    (Fls_AddressType)262144U, /* FlsSectorStartAddr (FlsSector_64)*/
    (Fls_AddressType)266240U, /* FlsSectorStartAddr (FlsSector_65)*/
    (Fls_AddressType)270336U, /* FlsSectorStartAddr (FlsSector_66)*/
    (Fls_AddressType)274432U, /* FlsSectorStartAddr (FlsSector_67)*/
    (Fls_AddressType)278528U, /* FlsSectorStartAddr (FlsSector_68)*/
    (Fls_AddressType)282624U, /* FlsSectorStartAddr (FlsSector_69)*/
    (Fls_AddressType)286720U, /* FlsSectorStartAddr (FlsSector_70)*/
    (Fls_AddressType)290816U, /* FlsSectorStartAddr (FlsSector_71)*/
    (Fls_AddressType)294912U, /* FlsSectorStartAddr (FlsSector_72)*/
    (Fls_AddressType)299008U, /* FlsSectorStartAddr (FlsSector_73)*/
    (Fls_AddressType)303104U, /* FlsSectorStartAddr (FlsSector_74)*/
    (Fls_AddressType)307200U, /* FlsSectorStartAddr (FlsSector_75)*/
    (Fls_AddressType)311296U, /* FlsSectorStartAddr (FlsSector_76)*/
    (Fls_AddressType)315392U, /* FlsSectorStartAddr (FlsSector_77)*/
    (Fls_AddressType)319488U, /* FlsSectorStartAddr (FlsSector_78)*/
    (Fls_AddressType)323584U, /* FlsSectorStartAddr (FlsSector_79)*/
    (Fls_AddressType)327680U, /* FlsSectorStartAddr (FlsSector_80)*/
    (Fls_AddressType)331776U, /* FlsSectorStartAddr (FlsSector_81)*/
    (Fls_AddressType)335872U, /* FlsSectorStartAddr (FlsSector_82)*/
    (Fls_AddressType)339968U, /* FlsSectorStartAddr (FlsSector_83)*/
    (Fls_AddressType)344064U, /* FlsSectorStartAddr (FlsSector_84)*/
    (Fls_AddressType)348160U, /* FlsSectorStartAddr (FlsSector_85)*/
    (Fls_AddressType)352256U, /* FlsSectorStartAddr (FlsSector_86)*/
    (Fls_AddressType)356352U, /* FlsSectorStartAddr (FlsSector_87)*/
    (Fls_AddressType)360448U, /* FlsSectorStartAddr (FlsSector_88)*/
    (Fls_AddressType)364544U, /* FlsSectorStartAddr (FlsSector_89)*/
    (Fls_AddressType)368640U, /* FlsSectorStartAddr (FlsSector_90)*/
    (Fls_AddressType)372736U, /* FlsSectorStartAddr (FlsSector_91)*/
    (Fls_AddressType)376832U, /* FlsSectorStartAddr (FlsSector_92)*/
    (Fls_AddressType)380928U, /* FlsSectorStartAddr (FlsSector_93)*/
    (Fls_AddressType)385024U, /* FlsSectorStartAddr (FlsSector_94)*/
    (Fls_AddressType)389120U, /* FlsSectorStartAddr (FlsSector_95)*/
    (Fls_AddressType)393216U, /* FlsSectorStartAddr (FlsSector_96)*/
    (Fls_AddressType)397312U, /* FlsSectorStartAddr (FlsSector_97)*/
    (Fls_AddressType)401408U, /* FlsSectorStartAddr (FlsSector_98)*/
    (Fls_AddressType)405504U, /* FlsSectorStartAddr (FlsSector_99)*/
    (Fls_AddressType)409600U, /* FlsSectorStartAddr (FlsSector_100)*/
    (Fls_AddressType)413696U, /* FlsSectorStartAddr (FlsSector_101)*/
    (Fls_AddressType)417792U, /* FlsSectorStartAddr (FlsSector_102)*/
    (Fls_AddressType)421888U, /* FlsSectorStartAddr (FlsSector_103)*/
    (Fls_AddressType)425984U, /* FlsSectorStartAddr (FlsSector_104)*/
    (Fls_AddressType)430080U, /* FlsSectorStartAddr (FlsSector_105)*/
    (Fls_AddressType)434176U, /* FlsSectorStartAddr (FlsSector_106)*/
    (Fls_AddressType)438272U, /* FlsSectorStartAddr (FlsSector_107)*/
    (Fls_AddressType)442368U, /* FlsSectorStartAddr (FlsSector_108)*/
    (Fls_AddressType)446464U, /* FlsSectorStartAddr (FlsSector_109)*/
    (Fls_AddressType)450560U, /* FlsSectorStartAddr (FlsSector_110)*/
    (Fls_AddressType)454656U, /* FlsSectorStartAddr (FlsSector_111)*/
    (Fls_AddressType)458752U, /* FlsSectorStartAddr (FlsSector_112)*/
    (Fls_AddressType)462848U, /* FlsSectorStartAddr (FlsSector_113)*/
    (Fls_AddressType)466944U, /* FlsSectorStartAddr (FlsSector_114)*/
    (Fls_AddressType)471040U, /* FlsSectorStartAddr (FlsSector_115)*/
    (Fls_AddressType)475136U, /* FlsSectorStartAddr (FlsSector_116)*/
    (Fls_AddressType)479232U, /* FlsSectorStartAddr (FlsSector_117)*/
    (Fls_AddressType)483328U, /* FlsSectorStartAddr (FlsSector_118)*/
    (Fls_AddressType)487424U, /* FlsSectorStartAddr (FlsSector_119)*/
    (Fls_AddressType)491520U, /* FlsSectorStartAddr (FlsSector_120)*/
    (Fls_AddressType)495616U, /* FlsSectorStartAddr (FlsSector_121)*/
    (Fls_AddressType)499712U, /* FlsSectorStartAddr (FlsSector_122)*/
    (Fls_AddressType)503808U, /* FlsSectorStartAddr (FlsSector_123)*/
    (Fls_AddressType)507904U, /* FlsSectorStartAddr (FlsSector_124)*/
    (Fls_AddressType)512000U, /* FlsSectorStartAddr (FlsSector_125)*/
    (Fls_AddressType)516096U, /* FlsSectorStartAddr (FlsSector_126)*/
    (Fls_AddressType)520192U /* FlsSectorStartAddr (FlsSector_127)*/
};

/* paSectorProgSize[] (FlsConfigSet) */
static CONST(Fls_LengthType, FLS_CONST) FlsConfigSet_aFlsProgSize[128] =
{
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_0) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_1) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_2) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_3) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_4) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_5) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_6) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_7) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_8) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_9) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_10) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_11) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_12) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_13) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_14) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_15) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_16) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_17) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_18) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_19) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_20) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_21) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_22) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_23) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_24) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_25) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_26) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_27) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_28) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_29) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_30) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_31) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_32) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_33) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_34) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_35) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_36) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_37) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_38) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_39) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_40) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_41) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_42) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_43) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_44) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_45) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_46) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_47) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_48) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_49) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_50) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_51) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_52) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_53) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_54) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_55) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_56) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_57) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_58) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_59) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_60) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_61) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_62) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_63) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_64) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_65) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_66) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_67) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_68) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_69) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_70) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_71) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_72) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_73) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_74) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_75) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_76) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_77) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_78) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_79) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_80) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_81) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_82) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_83) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_84) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_85) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_86) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_87) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_88) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_89) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_90) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_91) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_92) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_93) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_94) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_95) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_96) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_97) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_98) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_99) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_100) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_101) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_102) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_103) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_104) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_105) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_106) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_107) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_108) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_109) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_110) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_111) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_112) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_113) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_114) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_115) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_116) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_117) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_118) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_119) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_120) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_121) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_122) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_123) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_124) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_125) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD, /* FlsProgrammingSize (FlsSector_126) */
    (Fls_LengthType)FLS_WRITE_DOUBLE_WORD /* FlsProgrammingSize (FlsSector_127) */
};


/* paSectorPageSize[] (FlsConfigSet) */
static CONST(Fls_LengthType, FLS_CONST) FlsConfigSet_aFlsSectorPageSize[128] =
{
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_0) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_1) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_2) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_3) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_4) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_5) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_6) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_7) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_8) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_9) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_10) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_11) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_12) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_13) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_14) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_15) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_16) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_17) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_18) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_19) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_20) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_21) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_22) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_23) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_24) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_25) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_26) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_27) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_28) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_29) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_30) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_31) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_32) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_33) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_34) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_35) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_36) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_37) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_38) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_39) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_40) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_41) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_42) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_43) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_44) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_45) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_46) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_47) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_48) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_49) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_50) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_51) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_52) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_53) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_54) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_55) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_56) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_57) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_58) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_59) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_60) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_61) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_62) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_63) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_64) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_65) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_66) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_67) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_68) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_69) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_70) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_71) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_72) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_73) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_74) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_75) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_76) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_77) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_78) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_79) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_80) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_81) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_82) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_83) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_84) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_85) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_86) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_87) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_88) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_89) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_90) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_91) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_92) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_93) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_94) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_95) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_96) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_97) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_98) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_99) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_100) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_101) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_102) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_103) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_104) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_105) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_106) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_107) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_108) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_109) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_110) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_111) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_112) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_113) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_114) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_115) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_116) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_117) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_118) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_119) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_120) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_121) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_122) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_123) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_124) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_125) */
    (Fls_LengthType)8U, /* FlsPageSize (FlsSector_126) */
    (Fls_LengthType)8U /* FlsPageSize (FlsSector_127) */
};



static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_0_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x000000UL),    /* sectorStartAddressPtr */
    32U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_1_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x001000UL),    /* sectorStartAddressPtr */
    33U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_2_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x002000UL),    /* sectorStartAddressPtr */
    34U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_3_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x003000UL),    /* sectorStartAddressPtr */
    35U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_4_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x004000UL),    /* sectorStartAddressPtr */
    36U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_5_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x005000UL),    /* sectorStartAddressPtr */
    37U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_6_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x006000UL),    /* sectorStartAddressPtr */
    38U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_7_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x007000UL),    /* sectorStartAddressPtr */
    39U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_8_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x008000UL),    /* sectorStartAddressPtr */
    40U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_9_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x009000UL),    /* sectorStartAddressPtr */
    41U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_10_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x00a000UL),    /* sectorStartAddressPtr */
    42U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_11_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x00b000UL),    /* sectorStartAddressPtr */
    43U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_12_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x00c000UL),    /* sectorStartAddressPtr */
    44U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_13_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x00d000UL),    /* sectorStartAddressPtr */
    45U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_14_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x00e000UL),    /* sectorStartAddressPtr */
    46U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_15_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x00f000UL),    /* sectorStartAddressPtr */
    47U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_16_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x010000UL),    /* sectorStartAddressPtr */
    48U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_17_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x011000UL),    /* sectorStartAddressPtr */
    49U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_18_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x012000UL),    /* sectorStartAddressPtr */
    50U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_19_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x013000UL),    /* sectorStartAddressPtr */
    51U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_20_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x014000UL),    /* sectorStartAddressPtr */
    52U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_21_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x015000UL),    /* sectorStartAddressPtr */
    53U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_22_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x016000UL),    /* sectorStartAddressPtr */
    54U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_23_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x017000UL),    /* sectorStartAddressPtr */
    55U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_24_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x018000UL),    /* sectorStartAddressPtr */
    56U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_25_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x019000UL),    /* sectorStartAddressPtr */
    57U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_26_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x01a000UL),    /* sectorStartAddressPtr */
    58U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_27_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x01b000UL),    /* sectorStartAddressPtr */
    59U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_28_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x01c000UL),    /* sectorStartAddressPtr */
    60U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_29_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x01d000UL),    /* sectorStartAddressPtr */
    61U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_30_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x01e000UL),    /* sectorStartAddressPtr */
    62U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_31_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x01f000UL),    /* sectorStartAddressPtr */
    63U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_32_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x020000UL),    /* sectorStartAddressPtr */
    64U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_33_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x021000UL),    /* sectorStartAddressPtr */
    65U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_34_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x022000UL),    /* sectorStartAddressPtr */
    66U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_35_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x023000UL),    /* sectorStartAddressPtr */
    67U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_36_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x024000UL),    /* sectorStartAddressPtr */
    68U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_37_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x025000UL),    /* sectorStartAddressPtr */
    69U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_38_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x026000UL),    /* sectorStartAddressPtr */
    70U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_39_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x027000UL),    /* sectorStartAddressPtr */
    71U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_40_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x028000UL),    /* sectorStartAddressPtr */
    72U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_41_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x029000UL),    /* sectorStartAddressPtr */
    73U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_42_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x02a000UL),    /* sectorStartAddressPtr */
    74U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_43_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x02b000UL),    /* sectorStartAddressPtr */
    75U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_44_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x02c000UL),    /* sectorStartAddressPtr */
    76U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_45_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x02d000UL),    /* sectorStartAddressPtr */
    77U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_46_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x02e000UL),    /* sectorStartAddressPtr */
    78U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_47_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x02f000UL),    /* sectorStartAddressPtr */
    79U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_48_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x030000UL),    /* sectorStartAddressPtr */
    80U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_49_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x031000UL),    /* sectorStartAddressPtr */
    81U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_50_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x032000UL),    /* sectorStartAddressPtr */
    82U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_51_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x033000UL),    /* sectorStartAddressPtr */
    83U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_52_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x034000UL),    /* sectorStartAddressPtr */
    84U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_53_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x035000UL),    /* sectorStartAddressPtr */
    85U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_54_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x036000UL),    /* sectorStartAddressPtr */
    86U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_55_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x037000UL),    /* sectorStartAddressPtr */
    87U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_56_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x038000UL),    /* sectorStartAddressPtr */
    88U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_57_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x039000UL),    /* sectorStartAddressPtr */
    89U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_58_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x03a000UL),    /* sectorStartAddressPtr */
    90U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_59_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x03b000UL),    /* sectorStartAddressPtr */
    91U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_60_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x03c000UL),    /* sectorStartAddressPtr */
    92U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_61_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x03d000UL),    /* sectorStartAddressPtr */
    93U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_62_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x03e000UL),    /* sectorStartAddressPtr */
    94U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_63_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x03f000UL),    /* sectorStartAddressPtr */
    95U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_64_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x040000UL),    /* sectorStartAddressPtr */
    96U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_65_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x041000UL),    /* sectorStartAddressPtr */
    97U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_66_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x042000UL),    /* sectorStartAddressPtr */
    98U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_67_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x043000UL),    /* sectorStartAddressPtr */
    99U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_68_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x044000UL),    /* sectorStartAddressPtr */
    100U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_69_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x045000UL),    /* sectorStartAddressPtr */
    101U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_70_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x046000UL),    /* sectorStartAddressPtr */
    102U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_71_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x047000UL),    /* sectorStartAddressPtr */
    103U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_72_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x048000UL),    /* sectorStartAddressPtr */
    104U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_73_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x049000UL),    /* sectorStartAddressPtr */
    105U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_74_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x04a000UL),    /* sectorStartAddressPtr */
    106U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_75_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x04b000UL),    /* sectorStartAddressPtr */
    107U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_76_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x04c000UL),    /* sectorStartAddressPtr */
    108U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_77_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x04d000UL),    /* sectorStartAddressPtr */
    109U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_78_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x04e000UL),    /* sectorStartAddressPtr */
    110U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_79_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x04f000UL),    /* sectorStartAddressPtr */
    111U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_80_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x050000UL),    /* sectorStartAddressPtr */
    112U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_81_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x051000UL),    /* sectorStartAddressPtr */
    113U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_82_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x052000UL),    /* sectorStartAddressPtr */
    114U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_83_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x053000UL),    /* sectorStartAddressPtr */
    115U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_84_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x054000UL),    /* sectorStartAddressPtr */
    116U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_85_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x055000UL),    /* sectorStartAddressPtr */
    117U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_86_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x056000UL),    /* sectorStartAddressPtr */
    118U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_87_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x057000UL),    /* sectorStartAddressPtr */
    119U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_88_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x058000UL),    /* sectorStartAddressPtr */
    120U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_89_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x059000UL),    /* sectorStartAddressPtr */
    121U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_90_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x05a000UL),    /* sectorStartAddressPtr */
    122U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_91_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x05b000UL),    /* sectorStartAddressPtr */
    123U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_92_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x05c000UL),    /* sectorStartAddressPtr */
    124U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_93_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x05d000UL),    /* sectorStartAddressPtr */
    125U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_94_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x05e000UL),    /* sectorStartAddressPtr */
    126U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_95_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x05f000UL),    /* sectorStartAddressPtr */
    127U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_96_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x060000UL),    /* sectorStartAddressPtr */
    128U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_97_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x061000UL),    /* sectorStartAddressPtr */
    129U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_98_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x062000UL),    /* sectorStartAddressPtr */
    130U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_99_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x063000UL),    /* sectorStartAddressPtr */
    131U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_100_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x064000UL),    /* sectorStartAddressPtr */
    132U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_101_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x065000UL),    /* sectorStartAddressPtr */
    133U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_102_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x066000UL),    /* sectorStartAddressPtr */
    134U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_103_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x067000UL),    /* sectorStartAddressPtr */
    135U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_104_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x068000UL),    /* sectorStartAddressPtr */
    136U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_105_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x069000UL),    /* sectorStartAddressPtr */
    137U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_106_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x06a000UL),    /* sectorStartAddressPtr */
    138U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_107_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x06b000UL),    /* sectorStartAddressPtr */
    139U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_108_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x06c000UL),    /* sectorStartAddressPtr */
    140U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_109_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x06d000UL),    /* sectorStartAddressPtr */
    141U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_110_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x06e000UL),    /* sectorStartAddressPtr */
    142U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_111_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x06f000UL),    /* sectorStartAddressPtr */
    143U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_112_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x070000UL),    /* sectorStartAddressPtr */
    144U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_113_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x071000UL),    /* sectorStartAddressPtr */
    145U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_114_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x072000UL),    /* sectorStartAddressPtr */
    146U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_115_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x073000UL),    /* sectorStartAddressPtr */
    147U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_116_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x074000UL),    /* sectorStartAddressPtr */
    148U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_117_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x075000UL),    /* sectorStartAddressPtr */
    149U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_118_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x076000UL),    /* sectorStartAddressPtr */
    150U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_119_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x077000UL),    /* sectorStartAddressPtr */
    151U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_120_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x078000UL),    /* sectorStartAddressPtr */
    152U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_121_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x079000UL),    /* sectorStartAddressPtr */
    153U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_122_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x07a000UL),    /* sectorStartAddressPtr */
    154U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_123_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x07b000UL),    /* sectorStartAddressPtr */
    155U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_124_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x07c000UL),    /* sectorStartAddressPtr */
    156U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_125_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x07d000UL),    /* sectorStartAddressPtr */
    157U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_126_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x07e000UL),    /* sectorStartAddressPtr */
    158U    /* Sector location to calculate cfgCRC */            
};
static CONST(Fls_Flash_InternalSectorInfoType, FLS_CONST) FlsSector_127_FlsConfigSet_sInternalSectorInfo =
{
    /* 
    * @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types 
    * @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.
    */

    (volatile uint32*)(P_FLASH_BASE_ADDR + 0x07f000UL),    /* sectorStartAddressPtr */
    159U    /* Sector location to calculate cfgCRC */            
};

/*  FLASH physical sectorization description */
static CONSTP2CONST(Fls_Flash_InternalSectorInfoType, FLS_VAR, FLS_APPL_CONST) FlsConfigSet_aSectorList[128] =
{
    /* FLS_CODE_ARRAY_0_BLOCK_0_S000 */
    &FlsSector_0_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S001 */
    &FlsSector_1_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S002 */
    &FlsSector_2_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S003 */
    &FlsSector_3_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S004 */
    &FlsSector_4_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S005 */
    &FlsSector_5_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S006 */
    &FlsSector_6_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S007 */
    &FlsSector_7_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S008 */
    &FlsSector_8_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S009 */
    &FlsSector_9_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S010 */
    &FlsSector_10_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S011 */
    &FlsSector_11_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S012 */
    &FlsSector_12_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S013 */
    &FlsSector_13_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S014 */
    &FlsSector_14_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S015 */
    &FlsSector_15_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S016 */
    &FlsSector_16_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S017 */
    &FlsSector_17_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S018 */
    &FlsSector_18_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S019 */
    &FlsSector_19_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S020 */
    &FlsSector_20_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S021 */
    &FlsSector_21_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S022 */
    &FlsSector_22_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S023 */
    &FlsSector_23_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S024 */
    &FlsSector_24_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S025 */
    &FlsSector_25_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S026 */
    &FlsSector_26_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S027 */
    &FlsSector_27_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S028 */
    &FlsSector_28_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S029 */
    &FlsSector_29_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S030 */
    &FlsSector_30_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S031 */
    &FlsSector_31_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S032 */
    &FlsSector_32_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S033 */
    &FlsSector_33_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S034 */
    &FlsSector_34_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S035 */
    &FlsSector_35_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S036 */
    &FlsSector_36_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S037 */
    &FlsSector_37_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S038 */
    &FlsSector_38_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S039 */
    &FlsSector_39_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S040 */
    &FlsSector_40_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S041 */
    &FlsSector_41_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S042 */
    &FlsSector_42_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S043 */
    &FlsSector_43_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S044 */
    &FlsSector_44_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S045 */
    &FlsSector_45_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S046 */
    &FlsSector_46_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S047 */
    &FlsSector_47_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S048 */
    &FlsSector_48_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S049 */
    &FlsSector_49_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S050 */
    &FlsSector_50_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S051 */
    &FlsSector_51_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S052 */
    &FlsSector_52_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S053 */
    &FlsSector_53_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S054 */
    &FlsSector_54_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S055 */
    &FlsSector_55_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S056 */
    &FlsSector_56_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S057 */
    &FlsSector_57_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S058 */
    &FlsSector_58_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S059 */
    &FlsSector_59_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S060 */
    &FlsSector_60_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S061 */
    &FlsSector_61_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S062 */
    &FlsSector_62_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S063 */
    &FlsSector_63_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S064 */
    &FlsSector_64_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S065 */
    &FlsSector_65_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S066 */
    &FlsSector_66_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S067 */
    &FlsSector_67_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S068 */
    &FlsSector_68_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S069 */
    &FlsSector_69_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S070 */
    &FlsSector_70_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S071 */
    &FlsSector_71_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S072 */
    &FlsSector_72_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S073 */
    &FlsSector_73_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S074 */
    &FlsSector_74_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S075 */
    &FlsSector_75_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S076 */
    &FlsSector_76_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S077 */
    &FlsSector_77_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S078 */
    &FlsSector_78_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S079 */
    &FlsSector_79_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S080 */
    &FlsSector_80_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S081 */
    &FlsSector_81_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S082 */
    &FlsSector_82_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S083 */
    &FlsSector_83_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S084 */
    &FlsSector_84_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S085 */
    &FlsSector_85_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S086 */
    &FlsSector_86_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S087 */
    &FlsSector_87_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S088 */
    &FlsSector_88_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S089 */
    &FlsSector_89_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S090 */
    &FlsSector_90_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S091 */
    &FlsSector_91_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S092 */
    &FlsSector_92_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S093 */
    &FlsSector_93_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S094 */
    &FlsSector_94_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S095 */
    &FlsSector_95_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S096 */
    &FlsSector_96_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S097 */
    &FlsSector_97_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S098 */
    &FlsSector_98_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S099 */
    &FlsSector_99_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S100 */
    &FlsSector_100_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S101 */
    &FlsSector_101_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S102 */
    &FlsSector_102_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S103 */
    &FlsSector_103_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S104 */
    &FlsSector_104_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S105 */
    &FlsSector_105_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S106 */
    &FlsSector_106_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S107 */
    &FlsSector_107_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S108 */
    &FlsSector_108_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S109 */
    &FlsSector_109_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S110 */
    &FlsSector_110_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S111 */
    &FlsSector_111_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S112 */
    &FlsSector_112_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S113 */
    &FlsSector_113_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S114 */
    &FlsSector_114_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S115 */
    &FlsSector_115_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S116 */
    &FlsSector_116_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S117 */
    &FlsSector_117_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S118 */
    &FlsSector_118_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S119 */
    &FlsSector_119_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S120 */
    &FlsSector_120_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S121 */
    &FlsSector_121_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S122 */
    &FlsSector_122_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S123 */
    &FlsSector_123_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S124 */
    &FlsSector_124_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S125 */
    &FlsSector_125_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S126 */
    &FlsSector_126_FlsConfigSet_sInternalSectorInfo
    ,    /* FLS_CODE_ARRAY_0_BLOCK_0_S127 */
    &FlsSector_127_FlsConfigSet_sInternalSectorInfo
};


/* External QSPI flash parameters. */

/* paHwCh[] (FlsConfigSet) */
static CONST(Fls_HwChType, FLS_CONST) FlsConfigSet_paHwCh[128] =
{
    FLS_CH_INTERN, /* (FlsSector_0) */
    FLS_CH_INTERN, /* (FlsSector_1) */
    FLS_CH_INTERN, /* (FlsSector_2) */
    FLS_CH_INTERN, /* (FlsSector_3) */
    FLS_CH_INTERN, /* (FlsSector_4) */
    FLS_CH_INTERN, /* (FlsSector_5) */
    FLS_CH_INTERN, /* (FlsSector_6) */
    FLS_CH_INTERN, /* (FlsSector_7) */
    FLS_CH_INTERN, /* (FlsSector_8) */
    FLS_CH_INTERN, /* (FlsSector_9) */
    FLS_CH_INTERN, /* (FlsSector_10) */
    FLS_CH_INTERN, /* (FlsSector_11) */
    FLS_CH_INTERN, /* (FlsSector_12) */
    FLS_CH_INTERN, /* (FlsSector_13) */
    FLS_CH_INTERN, /* (FlsSector_14) */
    FLS_CH_INTERN, /* (FlsSector_15) */
    FLS_CH_INTERN, /* (FlsSector_16) */
    FLS_CH_INTERN, /* (FlsSector_17) */
    FLS_CH_INTERN, /* (FlsSector_18) */
    FLS_CH_INTERN, /* (FlsSector_19) */
    FLS_CH_INTERN, /* (FlsSector_20) */
    FLS_CH_INTERN, /* (FlsSector_21) */
    FLS_CH_INTERN, /* (FlsSector_22) */
    FLS_CH_INTERN, /* (FlsSector_23) */
    FLS_CH_INTERN, /* (FlsSector_24) */
    FLS_CH_INTERN, /* (FlsSector_25) */
    FLS_CH_INTERN, /* (FlsSector_26) */
    FLS_CH_INTERN, /* (FlsSector_27) */
    FLS_CH_INTERN, /* (FlsSector_28) */
    FLS_CH_INTERN, /* (FlsSector_29) */
    FLS_CH_INTERN, /* (FlsSector_30) */
    FLS_CH_INTERN, /* (FlsSector_31) */
    FLS_CH_INTERN, /* (FlsSector_32) */
    FLS_CH_INTERN, /* (FlsSector_33) */
    FLS_CH_INTERN, /* (FlsSector_34) */
    FLS_CH_INTERN, /* (FlsSector_35) */
    FLS_CH_INTERN, /* (FlsSector_36) */
    FLS_CH_INTERN, /* (FlsSector_37) */
    FLS_CH_INTERN, /* (FlsSector_38) */
    FLS_CH_INTERN, /* (FlsSector_39) */
    FLS_CH_INTERN, /* (FlsSector_40) */
    FLS_CH_INTERN, /* (FlsSector_41) */
    FLS_CH_INTERN, /* (FlsSector_42) */
    FLS_CH_INTERN, /* (FlsSector_43) */
    FLS_CH_INTERN, /* (FlsSector_44) */
    FLS_CH_INTERN, /* (FlsSector_45) */
    FLS_CH_INTERN, /* (FlsSector_46) */
    FLS_CH_INTERN, /* (FlsSector_47) */
    FLS_CH_INTERN, /* (FlsSector_48) */
    FLS_CH_INTERN, /* (FlsSector_49) */
    FLS_CH_INTERN, /* (FlsSector_50) */
    FLS_CH_INTERN, /* (FlsSector_51) */
    FLS_CH_INTERN, /* (FlsSector_52) */
    FLS_CH_INTERN, /* (FlsSector_53) */
    FLS_CH_INTERN, /* (FlsSector_54) */
    FLS_CH_INTERN, /* (FlsSector_55) */
    FLS_CH_INTERN, /* (FlsSector_56) */
    FLS_CH_INTERN, /* (FlsSector_57) */
    FLS_CH_INTERN, /* (FlsSector_58) */
    FLS_CH_INTERN, /* (FlsSector_59) */
    FLS_CH_INTERN, /* (FlsSector_60) */
    FLS_CH_INTERN, /* (FlsSector_61) */
    FLS_CH_INTERN, /* (FlsSector_62) */
    FLS_CH_INTERN, /* (FlsSector_63) */
    FLS_CH_INTERN, /* (FlsSector_64) */
    FLS_CH_INTERN, /* (FlsSector_65) */
    FLS_CH_INTERN, /* (FlsSector_66) */
    FLS_CH_INTERN, /* (FlsSector_67) */
    FLS_CH_INTERN, /* (FlsSector_68) */
    FLS_CH_INTERN, /* (FlsSector_69) */
    FLS_CH_INTERN, /* (FlsSector_70) */
    FLS_CH_INTERN, /* (FlsSector_71) */
    FLS_CH_INTERN, /* (FlsSector_72) */
    FLS_CH_INTERN, /* (FlsSector_73) */
    FLS_CH_INTERN, /* (FlsSector_74) */
    FLS_CH_INTERN, /* (FlsSector_75) */
    FLS_CH_INTERN, /* (FlsSector_76) */
    FLS_CH_INTERN, /* (FlsSector_77) */
    FLS_CH_INTERN, /* (FlsSector_78) */
    FLS_CH_INTERN, /* (FlsSector_79) */
    FLS_CH_INTERN, /* (FlsSector_80) */
    FLS_CH_INTERN, /* (FlsSector_81) */
    FLS_CH_INTERN, /* (FlsSector_82) */
    FLS_CH_INTERN, /* (FlsSector_83) */
    FLS_CH_INTERN, /* (FlsSector_84) */
    FLS_CH_INTERN, /* (FlsSector_85) */
    FLS_CH_INTERN, /* (FlsSector_86) */
    FLS_CH_INTERN, /* (FlsSector_87) */
    FLS_CH_INTERN, /* (FlsSector_88) */
    FLS_CH_INTERN, /* (FlsSector_89) */
    FLS_CH_INTERN, /* (FlsSector_90) */
    FLS_CH_INTERN, /* (FlsSector_91) */
    FLS_CH_INTERN, /* (FlsSector_92) */
    FLS_CH_INTERN, /* (FlsSector_93) */
    FLS_CH_INTERN, /* (FlsSector_94) */
    FLS_CH_INTERN, /* (FlsSector_95) */
    FLS_CH_INTERN, /* (FlsSector_96) */
    FLS_CH_INTERN, /* (FlsSector_97) */
    FLS_CH_INTERN, /* (FlsSector_98) */
    FLS_CH_INTERN, /* (FlsSector_99) */
    FLS_CH_INTERN, /* (FlsSector_100) */
    FLS_CH_INTERN, /* (FlsSector_101) */
    FLS_CH_INTERN, /* (FlsSector_102) */
    FLS_CH_INTERN, /* (FlsSector_103) */
    FLS_CH_INTERN, /* (FlsSector_104) */
    FLS_CH_INTERN, /* (FlsSector_105) */
    FLS_CH_INTERN, /* (FlsSector_106) */
    FLS_CH_INTERN, /* (FlsSector_107) */
    FLS_CH_INTERN, /* (FlsSector_108) */
    FLS_CH_INTERN, /* (FlsSector_109) */
    FLS_CH_INTERN, /* (FlsSector_110) */
    FLS_CH_INTERN, /* (FlsSector_111) */
    FLS_CH_INTERN, /* (FlsSector_112) */
    FLS_CH_INTERN, /* (FlsSector_113) */
    FLS_CH_INTERN, /* (FlsSector_114) */
    FLS_CH_INTERN, /* (FlsSector_115) */
    FLS_CH_INTERN, /* (FlsSector_116) */
    FLS_CH_INTERN, /* (FlsSector_117) */
    FLS_CH_INTERN, /* (FlsSector_118) */
    FLS_CH_INTERN, /* (FlsSector_119) */
    FLS_CH_INTERN, /* (FlsSector_120) */
    FLS_CH_INTERN, /* (FlsSector_121) */
    FLS_CH_INTERN, /* (FlsSector_122) */
    FLS_CH_INTERN, /* (FlsSector_123) */
    FLS_CH_INTERN, /* (FlsSector_124) */
    FLS_CH_INTERN, /* (FlsSector_125) */
    FLS_CH_INTERN, /* (FlsSector_126) */
    FLS_CH_INTERN /* (FlsSector_127) */
};

/* paSectorHwAddress[] (FlsConfigSet) */
static CONST(Fls_AddressType, FLS_CONST) FlsConfigSet_paSectorHwAddress[128] =
{
    (Fls_AddressType)0U, /* (FlsSector_0) */
    (Fls_AddressType)0U, /* (FlsSector_1) */
    (Fls_AddressType)0U, /* (FlsSector_2) */
    (Fls_AddressType)0U, /* (FlsSector_3) */
    (Fls_AddressType)0U, /* (FlsSector_4) */
    (Fls_AddressType)0U, /* (FlsSector_5) */
    (Fls_AddressType)0U, /* (FlsSector_6) */
    (Fls_AddressType)0U, /* (FlsSector_7) */
    (Fls_AddressType)0U, /* (FlsSector_8) */
    (Fls_AddressType)0U, /* (FlsSector_9) */
    (Fls_AddressType)0U, /* (FlsSector_10) */
    (Fls_AddressType)0U, /* (FlsSector_11) */
    (Fls_AddressType)0U, /* (FlsSector_12) */
    (Fls_AddressType)0U, /* (FlsSector_13) */
    (Fls_AddressType)0U, /* (FlsSector_14) */
    (Fls_AddressType)0U, /* (FlsSector_15) */
    (Fls_AddressType)0U, /* (FlsSector_16) */
    (Fls_AddressType)0U, /* (FlsSector_17) */
    (Fls_AddressType)0U, /* (FlsSector_18) */
    (Fls_AddressType)0U, /* (FlsSector_19) */
    (Fls_AddressType)0U, /* (FlsSector_20) */
    (Fls_AddressType)0U, /* (FlsSector_21) */
    (Fls_AddressType)0U, /* (FlsSector_22) */
    (Fls_AddressType)0U, /* (FlsSector_23) */
    (Fls_AddressType)0U, /* (FlsSector_24) */
    (Fls_AddressType)0U, /* (FlsSector_25) */
    (Fls_AddressType)0U, /* (FlsSector_26) */
    (Fls_AddressType)0U, /* (FlsSector_27) */
    (Fls_AddressType)0U, /* (FlsSector_28) */
    (Fls_AddressType)0U, /* (FlsSector_29) */
    (Fls_AddressType)0U, /* (FlsSector_30) */
    (Fls_AddressType)0U, /* (FlsSector_31) */
    (Fls_AddressType)0U, /* (FlsSector_32) */
    (Fls_AddressType)0U, /* (FlsSector_33) */
    (Fls_AddressType)0U, /* (FlsSector_34) */
    (Fls_AddressType)0U, /* (FlsSector_35) */
    (Fls_AddressType)0U, /* (FlsSector_36) */
    (Fls_AddressType)0U, /* (FlsSector_37) */
    (Fls_AddressType)0U, /* (FlsSector_38) */
    (Fls_AddressType)0U, /* (FlsSector_39) */
    (Fls_AddressType)0U, /* (FlsSector_40) */
    (Fls_AddressType)0U, /* (FlsSector_41) */
    (Fls_AddressType)0U, /* (FlsSector_42) */
    (Fls_AddressType)0U, /* (FlsSector_43) */
    (Fls_AddressType)0U, /* (FlsSector_44) */
    (Fls_AddressType)0U, /* (FlsSector_45) */
    (Fls_AddressType)0U, /* (FlsSector_46) */
    (Fls_AddressType)0U, /* (FlsSector_47) */
    (Fls_AddressType)0U, /* (FlsSector_48) */
    (Fls_AddressType)0U, /* (FlsSector_49) */
    (Fls_AddressType)0U, /* (FlsSector_50) */
    (Fls_AddressType)0U, /* (FlsSector_51) */
    (Fls_AddressType)0U, /* (FlsSector_52) */
    (Fls_AddressType)0U, /* (FlsSector_53) */
    (Fls_AddressType)0U, /* (FlsSector_54) */
    (Fls_AddressType)0U, /* (FlsSector_55) */
    (Fls_AddressType)0U, /* (FlsSector_56) */
    (Fls_AddressType)0U, /* (FlsSector_57) */
    (Fls_AddressType)0U, /* (FlsSector_58) */
    (Fls_AddressType)0U, /* (FlsSector_59) */
    (Fls_AddressType)0U, /* (FlsSector_60) */
    (Fls_AddressType)0U, /* (FlsSector_61) */
    (Fls_AddressType)0U, /* (FlsSector_62) */
    (Fls_AddressType)0U, /* (FlsSector_63) */
    (Fls_AddressType)0U, /* (FlsSector_64) */
    (Fls_AddressType)0U, /* (FlsSector_65) */
    (Fls_AddressType)0U, /* (FlsSector_66) */
    (Fls_AddressType)0U, /* (FlsSector_67) */
    (Fls_AddressType)0U, /* (FlsSector_68) */
    (Fls_AddressType)0U, /* (FlsSector_69) */
    (Fls_AddressType)0U, /* (FlsSector_70) */
    (Fls_AddressType)0U, /* (FlsSector_71) */
    (Fls_AddressType)0U, /* (FlsSector_72) */
    (Fls_AddressType)0U, /* (FlsSector_73) */
    (Fls_AddressType)0U, /* (FlsSector_74) */
    (Fls_AddressType)0U, /* (FlsSector_75) */
    (Fls_AddressType)0U, /* (FlsSector_76) */
    (Fls_AddressType)0U, /* (FlsSector_77) */
    (Fls_AddressType)0U, /* (FlsSector_78) */
    (Fls_AddressType)0U, /* (FlsSector_79) */
    (Fls_AddressType)0U, /* (FlsSector_80) */
    (Fls_AddressType)0U, /* (FlsSector_81) */
    (Fls_AddressType)0U, /* (FlsSector_82) */
    (Fls_AddressType)0U, /* (FlsSector_83) */
    (Fls_AddressType)0U, /* (FlsSector_84) */
    (Fls_AddressType)0U, /* (FlsSector_85) */
    (Fls_AddressType)0U, /* (FlsSector_86) */
    (Fls_AddressType)0U, /* (FlsSector_87) */
    (Fls_AddressType)0U, /* (FlsSector_88) */
    (Fls_AddressType)0U, /* (FlsSector_89) */
    (Fls_AddressType)0U, /* (FlsSector_90) */
    (Fls_AddressType)0U, /* (FlsSector_91) */
    (Fls_AddressType)0U, /* (FlsSector_92) */
    (Fls_AddressType)0U, /* (FlsSector_93) */
    (Fls_AddressType)0U, /* (FlsSector_94) */
    (Fls_AddressType)0U, /* (FlsSector_95) */
    (Fls_AddressType)0U, /* (FlsSector_96) */
    (Fls_AddressType)0U, /* (FlsSector_97) */
    (Fls_AddressType)0U, /* (FlsSector_98) */
    (Fls_AddressType)0U, /* (FlsSector_99) */
    (Fls_AddressType)0U, /* (FlsSector_100) */
    (Fls_AddressType)0U, /* (FlsSector_101) */
    (Fls_AddressType)0U, /* (FlsSector_102) */
    (Fls_AddressType)0U, /* (FlsSector_103) */
    (Fls_AddressType)0U, /* (FlsSector_104) */
    (Fls_AddressType)0U, /* (FlsSector_105) */
    (Fls_AddressType)0U, /* (FlsSector_106) */
    (Fls_AddressType)0U, /* (FlsSector_107) */
    (Fls_AddressType)0U, /* (FlsSector_108) */
    (Fls_AddressType)0U, /* (FlsSector_109) */
    (Fls_AddressType)0U, /* (FlsSector_110) */
    (Fls_AddressType)0U, /* (FlsSector_111) */
    (Fls_AddressType)0U, /* (FlsSector_112) */
    (Fls_AddressType)0U, /* (FlsSector_113) */
    (Fls_AddressType)0U, /* (FlsSector_114) */
    (Fls_AddressType)0U, /* (FlsSector_115) */
    (Fls_AddressType)0U, /* (FlsSector_116) */
    (Fls_AddressType)0U, /* (FlsSector_117) */
    (Fls_AddressType)0U, /* (FlsSector_118) */
    (Fls_AddressType)0U, /* (FlsSector_119) */
    (Fls_AddressType)0U, /* (FlsSector_120) */
    (Fls_AddressType)0U, /* (FlsSector_121) */
    (Fls_AddressType)0U, /* (FlsSector_122) */
    (Fls_AddressType)0U, /* (FlsSector_123) */
    (Fls_AddressType)0U, /* (FlsSector_124) */
    (Fls_AddressType)0U, /* (FlsSector_125) */
    (Fls_AddressType)0U, /* (FlsSector_126) */
    (Fls_AddressType)0U /* (FlsSector_127) */
};




/**
* @brief        Structure used to set function pointers notification, working mode
*/
/* Fls module initialization data (FlsConfigSet)*/
/* @violates @ref fls_pbcfg_c_REF_5 Could be made static */

CONST( Fls_ConfigType, FLS_CONST) Fls_Config=
{
    /* @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types */
    /* @violates @ref fls_pbcfg_c_REF_3 Cast from pointer to pointer */
    /* @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.*/
    (Fls_AcErasePtrType)&Fls_Flash_AccessCode, /* FlsAcErase */
    /* @violates @ref fls_pbcfg_c_REF_2 Conversions involing function pointers must be to/from integral types */
    /* @violates @ref fls_pbcfg_c_REF_3 Cast from pointer to pointer */
    /* @violates @ref fls_pbcfg_c_REF_8 A cast should not be performed between a pointer type and an integral type.*/
    (Fls_AcWritePtrType)&Fls_Flash_AccessCode, /* FlsAcWrite */
    NULL_PTR, /* FlsACCallback */  
    NULL_PTR, /* FlsJobEndNotification */
    NULL_PTR, /* FlsJobErrorNotification */  
    NULL_PTR, /* FlsStartFlashAccessNotif */
    NULL_PTR, /* FlsFinishedFlashAccessNotif */
    MEMIF_MODE_SLOW, /* FlsDefaultMode */
    1048576U, /* FlsMaxReadFastMode */
    1024U, /* FlsMaxReadNormalMode */
    256U, /* FlsMaxWriteFastMode */
    8U, /* FlsMaxWriteNormalMode */
    128U, /* FlsSectorCount */
    &FlsConfigSet_aFlsSectorEndAddr,                /* (*paSectorEndAddr)[]  */
    &FlsConfigSet_aFlsSectorStartAddr,              /* (*paSectorStartAddr)[]  */
    &FlsConfigSet_aFlsSectorSize,                   /* (*paSectorSize)[]  */
    &FlsConfigSet_aFlsNumberOfSector,               /* (*paNumberOfSector)[]  */
    &FlsConfigSet_aSectorList,                      /* (*pSectorList)[] */
    &FlsConfigSet_aFlsSectorFlags,                  /* (*paSectorFlags)[] */
    &FlsConfigSet_aFlsProgSize,                     /* (*paSectorProgSize)[] */
    &FlsConfigSet_aFlsSectorPageSize,               /* (*paSectorPageSize)[] */    
    &FlsConfigSet_aFlsSectorUnlock,                 /* (*paSectorUnlock)[] */
    &FlsConfigSet_paHwCh,                           /* (*paHwCh)[] */
    &FlsConfigSet_paSectorHwAddress,                /* (*paSectorHwAddress)[] */
    NULL_PTR, /* pFlsQspiCfgConfig */
    59420U /* configCrc */
};
#define FLS_STOP_SEC_CONFIG_DATA_UNSPECIFIED
/* 
* @violates @ref fls_pbcfg_c_REF_1 Only preprocessor statements
* and comments before '#include'
*/
#include "Fls_MemMap.h"


#ifdef __cplusplus
}
#endif

/** @}*/
