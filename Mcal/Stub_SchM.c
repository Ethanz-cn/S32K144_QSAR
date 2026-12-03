/**
 *-----------------------------------------------------------------------------
 * Project: S32K144_QSAR Project
 * Module: Mcal
 * FileName: Stub_SchM.c
 * Author: Ethan_z
 * CreateDate: 2026-08-09 16:42:37
 * Description: 
 *-----------------------------------------------------------------------------
 */

#include "Critical.h"

#define cfgMAX_SYSCALL_INTERRUPT_PRIORITY    ((0x01) << (8-4))
// #define DISABLE_INTERRUPTS()                  PortRaiseBASEPRI()
// #define ENABLE_INTERRUPTS()                   PortSetBASEPRI( 0 )


static inline void PortRaiseBASEPRI( void )
{
    uint32_t ulNewBASEPRI;

    __asm volatile
    (
        "   mov %0, %1                                              \n"
        "   msr basepri, %0                                         \n"
        "   isb                                                     \n"
        "   dsb                                                     \n"
        : "=r" ( ulNewBASEPRI )
        : "i" ( cfgMAX_SYSCALL_INTERRUPT_PRIORITY )
        : "memory"
    );
}

static inline void PortSetBASEPRI( uint32_t ulNewMaskValue )
{
    __asm volatile
    (
        "   msr basepri, %0 " ::"r" ( ulNewMaskValue ) : "memory"
    );
}

/*I2c*/
void SchM_Enter_I2c_I2C_EXCLUSIVE_AREA_00(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_I2c_I2C_EXCLUSIVE_AREA_00(void)
{
    ENABLE_INTERRUPTS();
}

/*Adc*/
void SchM_Enter_Adc_ADC_EXCLUSIVE_AREA_18(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Adc_ADC_EXCLUSIVE_AREA_18(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Adc_ADC_EXCLUSIVE_AREA_24(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Adc_ADC_EXCLUSIVE_AREA_24(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Adc_ADC_EXCLUSIVE_AREA_27(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Adc_ADC_EXCLUSIVE_AREA_27(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Adc_ADC_EXCLUSIVE_AREA_00(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Adc_ADC_EXCLUSIVE_AREA_00(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Adc_ADC_EXCLUSIVE_AREA_06(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Adc_ADC_EXCLUSIVE_AREA_06(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Adc_ADC_EXCLUSIVE_AREA_08(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Adc_ADC_EXCLUSIVE_AREA_08(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Adc_ADC_EXCLUSIVE_AREA_12(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Adc_ADC_EXCLUSIVE_AREA_12(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Adc_ADC_EXCLUSIVE_AREA_28(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Adc_ADC_EXCLUSIVE_AREA_28(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Adc_ADC_EXCLUSIVE_AREA_15(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Adc_ADC_EXCLUSIVE_AREA_15(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Adc_ADC_EXCLUSIVE_AREA_03(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Adc_ADC_EXCLUSIVE_AREA_03(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Adc_ADC_EXCLUSIVE_AREA_13(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Adc_ADC_EXCLUSIVE_AREA_13(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Adc_ADC_EXCLUSIVE_AREA_16(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Adc_ADC_EXCLUSIVE_AREA_16(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Adc_ADC_EXCLUSIVE_AREA_31(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Adc_ADC_EXCLUSIVE_AREA_31(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Adc_ADC_EXCLUSIVE_AREA_10(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Adc_ADC_EXCLUSIVE_AREA_10(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Adc_ADC_EXCLUSIVE_AREA_14(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Adc_ADC_EXCLUSIVE_AREA_14(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Adc_ADC_EXCLUSIVE_AREA_32(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Adc_ADC_EXCLUSIVE_AREA_32(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Adc_ADC_EXCLUSIVE_AREA_05(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Adc_ADC_EXCLUSIVE_AREA_05(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Adc_ADC_EXCLUSIVE_AREA_25(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Adc_ADC_EXCLUSIVE_AREA_25(void)
{
    ENABLE_INTERRUPTS();
}

/*Pwm*/
void SchM_Enter_Pwm_PWM_EXCLUSIVE_AREA_01(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Pwm_PWM_EXCLUSIVE_AREA_01(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Pwm_PWM_EXCLUSIVE_AREA_00(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Pwm_PWM_EXCLUSIVE_AREA_00(void)
{
    ENABLE_INTERRUPTS();
}

/*Icu*/
void SchM_Enter_Icu_ICU_EXCLUSIVE_AREA_00(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Icu_ICU_EXCLUSIVE_AREA_00(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Icu_ICU_EXCLUSIVE_AREA_01(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Icu_ICU_EXCLUSIVE_AREA_01(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Icu_ICU_EXCLUSIVE_AREA_04(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Icu_ICU_EXCLUSIVE_AREA_04(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Icu_ICU_EXCLUSIVE_AREA_08(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Icu_ICU_EXCLUSIVE_AREA_08(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Icu_ICU_EXCLUSIVE_AREA_07(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Icu_ICU_EXCLUSIVE_AREA_07(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Icu_ICU_EXCLUSIVE_AREA_06(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Icu_ICU_EXCLUSIVE_AREA_06(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Icu_ICU_EXCLUSIVE_AREA_11(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Icu_ICU_EXCLUSIVE_AREA_11(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Icu_ICU_EXCLUSIVE_AREA_12(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Icu_ICU_EXCLUSIVE_AREA_12(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Icu_ICU_EXCLUSIVE_AREA_16(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Icu_ICU_EXCLUSIVE_AREA_16(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Icu_ICU_EXCLUSIVE_AREA_21(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Icu_ICU_EXCLUSIVE_AREA_21(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Icu_ICU_EXCLUSIVE_AREA_23(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Icu_ICU_EXCLUSIVE_AREA_23(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Icu_ICU_EXCLUSIVE_AREA_22(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Icu_ICU_EXCLUSIVE_AREA_22(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Icu_ICU_EXCLUSIVE_AREA_26(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Icu_ICU_EXCLUSIVE_AREA_26(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Icu_ICU_EXCLUSIVE_AREA_13(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Icu_ICU_EXCLUSIVE_AREA_13(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Icu_ICU_EXCLUSIVE_AREA_31(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Icu_ICU_EXCLUSIVE_AREA_31(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Icu_ICU_EXCLUSIVE_AREA_35(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Icu_ICU_EXCLUSIVE_AREA_35(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Icu_ICU_EXCLUSIVE_AREA_36(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Icu_ICU_EXCLUSIVE_AREA_36(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Icu_ICU_EXCLUSIVE_AREA_61(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Icu_ICU_EXCLUSIVE_AREA_61(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Icu_ICU_EXCLUSIVE_AREA_62(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Icu_ICU_EXCLUSIVE_AREA_62(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Icu_ICU_EXCLUSIVE_AREA_14(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Icu_ICU_EXCLUSIVE_AREA_14(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Icu_ICU_EXCLUSIVE_AREA_19(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Icu_ICU_EXCLUSIVE_AREA_19(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Icu_ICU_EXCLUSIVE_AREA_30(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Icu_ICU_EXCLUSIVE_AREA_30(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Icu_ICU_EXCLUSIVE_AREA_34(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Icu_ICU_EXCLUSIVE_AREA_34(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Icu_ICU_EXCLUSIVE_AREA_64(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Icu_ICU_EXCLUSIVE_AREA_64(void)
{
    ENABLE_INTERRUPTS();
}

/*Gpt*/
void SchM_Enter_Gpt_GPT_EXCLUSIVE_AREA_08(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Gpt_GPT_EXCLUSIVE_AREA_08(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Gpt_GPT_EXCLUSIVE_AREA_15(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Gpt_GPT_EXCLUSIVE_AREA_15(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Gpt_GPT_EXCLUSIVE_AREA_07(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Gpt_GPT_EXCLUSIVE_AREA_07(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Gpt_GPT_EXCLUSIVE_AREA_14(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Gpt_GPT_EXCLUSIVE_AREA_14(void)
{
    ENABLE_INTERRUPTS();
}

/*Spi*/
void SchM_Enter_Spi_SPI_EXCLUSIVE_AREA_01(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Spi_SPI_EXCLUSIVE_AREA_01(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Spi_SPI_EXCLUSIVE_AREA_02(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Spi_SPI_EXCLUSIVE_AREA_02(void)
{
    ENABLE_INTERRUPTS();
}

/*Can*/
void SchM_Enter_Can_CAN_EXCLUSIVE_AREA_06(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Can_CAN_EXCLUSIVE_AREA_06(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Can_CAN_EXCLUSIVE_AREA_07(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Can_CAN_EXCLUSIVE_AREA_07(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Can_CAN_EXCLUSIVE_AREA_08(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Can_CAN_EXCLUSIVE_AREA_08(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Can_CAN_EXCLUSIVE_AREA_03(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Can_CAN_EXCLUSIVE_AREA_03(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Can_CAN_EXCLUSIVE_AREA_13(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Can_CAN_EXCLUSIVE_AREA_13(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Can_CAN_EXCLUSIVE_AREA_09(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Can_CAN_EXCLUSIVE_AREA_09(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Can_CAN_EXCLUSIVE_AREA_04(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Can_CAN_EXCLUSIVE_AREA_04(void)
{
    ENABLE_INTERRUPTS();
}

void SchM_Enter_Can_CAN_EXCLUSIVE_AREA_05(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Can_CAN_EXCLUSIVE_AREA_05(void)
{
    ENABLE_INTERRUPTS();
}
/*Fls*/
void SchM_Enter_Fls_FLS_EXCLUSIVE_AREA_00(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Fls_FLS_EXCLUSIVE_AREA_00(void)
{
    ENABLE_INTERRUPTS();
}
void SchM_Enter_Fls_FLS_EXCLUSIVE_AREA_10(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Fls_FLS_EXCLUSIVE_AREA_10(void)
{
    ENABLE_INTERRUPTS();
}
void SchM_Enter_Fls_FLS_EXCLUSIVE_AREA_11(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Fls_FLS_EXCLUSIVE_AREA_11(void)
{
    ENABLE_INTERRUPTS();
}
void SchM_Enter_Fls_FLS_EXCLUSIVE_AREA_12(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Fls_FLS_EXCLUSIVE_AREA_12(void)
{
    ENABLE_INTERRUPTS();
}
void SchM_Enter_Fls_FLS_EXCLUSIVE_AREA_13(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Fls_FLS_EXCLUSIVE_AREA_13(void)
{
    ENABLE_INTERRUPTS();
}
void SchM_Enter_Fls_FLS_EXCLUSIVE_AREA_14(void)
{
    DISABLE_INTERRUPTS();
}
void SchM_Exit_Fls_FLS_EXCLUSIVE_AREA_14(void)
{
    ENABLE_INTERRUPTS();
}
