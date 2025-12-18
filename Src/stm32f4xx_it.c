/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    stm32f4xx_it.c
  * @brief   Interrupt Service Routines.
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "main.h"
#include "stm32f4xx_it.h"
#include "seg7.h"

/* External variables --------------------------------------------------------*/
extern HCD_HandleTypeDef hhcd_USB_OTG_FS;
extern TIM_HandleTypeDef htim7;

/* USER CODE BEGIN EV */
extern char paddle_pos;
extern int Game_State;
extern int Score;
extern int Miss_Count;
extern int Max_Misses;
extern int Tempo_Increment;
extern int get_display_for_note(int note);

/* Game globals from main.c */
extern int TONE, COUNT, INDEX, Save_Note;
extern char Music_ON, DIM_Enable;
extern char ramp, RED_BRT, GREEN_BRT, BLUE_BRT;
extern int Vibrato_Count, Vibrato_Rate, Vibrato_Depth;
extern char Animate_On;
extern int Delay_counter, Delay_msec;
extern char *Message_Pointer, *Save_Pointer;
extern char Message_Length;
extern Music Song[];
/* USER CODE END EV */
// Cortex-M4 Processor Handlers
void SysTick_Handler(void)
{
  COUNT++;
  Vibrato_Count++;

  if (Vibrato_Count >= Vibrato_Rate)
  {
    Vibrato_Count = 0;
    if (Song[INDEX].note > 0)
    {
      Song[INDEX].note += Vibrato_Depth;
      if (Song[INDEX].note > (Save_Note + Vibrato_Depth))
        Song[INDEX].note = Save_Note - Vibrato_Depth;
    }
  }

  if (Animate_On)
  {
    Delay_counter++;
    if (Delay_counter > Delay_msec)
    {
      Delay_counter = 0;
      for (int i = 0; i < 8; i++)
        Seven_Segment_Digit(7 - i, *(Message_Pointer + i), 0);

      Message_Pointer++;
      if ((Message_Pointer - Save_Pointer) >= (Message_Length - 8))
        Message_Pointer = Save_Pointer;
    }
  }

  HAL_IncTick();
}

// TIM7 Interrupt
void TIM7_IRQHandler(void)
{
  TONE++;
  ramp++;

  if (Music_ON && Game_State == 1)
  {
    if ((Song[INDEX].note > 0) &&
        ((Song[INDEX].tempo / Song[INDEX].size - Song[INDEX].space) > COUNT))
    {
      if (Song[INDEX].note <= TONE)
      {
        int d = get_display_for_note(Song[INDEX].note);
        if (d == paddle_pos) GPIOD->ODR ^= 1;
        else GPIOD->ODR &= ~1;
        TONE = 0;
      }
    }
    else if (Song[INDEX].tempo / Song[INDEX].size > COUNT)
    {
      TONE = 0;
      GPIOD->ODR &= ~1;
    }
    else if (Song[INDEX].tempo / Song[INDEX].size == COUNT)
    {
      GPIOD->ODR &= ~1;

      int d = get_display_for_note(Song[INDEX].note);

         if (d == paddle_pos)
         {
             Score++;
             Miss_Count = 0;
         }
         else
         {
             Miss_Count++;

             // FAIL CHECK
             if (Miss_Count >= Max_Misses)
             {
                 Game_State = 3;   // GAME OVER
                 Music_ON = 0;
                 return;           // exit ISR immediately
             }
         }

      COUNT = 0;
      TONE = 0;

      if (!Song[INDEX].end)
      {
        INDEX++;
        Save_Note = Song[INDEX].note;
      }
      else
      {
        if (Miss_Count >= Max_Misses)
        {
          Game_State = 3;
        }
        else
        {
          Game_State = 2;
          for (int i = 0; i < 100 && !Song[i].end; i++)
          {
            Song[i].tempo -= Tempo_Increment;
            if (Song[i].tempo < 500) Song[i].tempo = 500;
          }
          INDEX = 0;
          Save_Note = Song[0].note;
        }
      }
    }
  }
  else
  {
    TONE = 0;
    COUNT = 0;
  }

  if (DIM_Enable)
  {
    if (RED_BRT <= ramp)   GPIOD->ODR |= (1 << 15);
    else                  GPIOD->ODR &= ~(1 << 15);
    if (BLUE_BRT <= ramp)  GPIOD->ODR |= (1 << 14);
    else                  GPIOD->ODR &= ~(1 << 14);
    if (GREEN_BRT <= ramp) GPIOD->ODR |= (1 << 13);
    else                  GPIOD->ODR &= ~(1 << 13);
  }

  HAL_TIM_IRQHandler(&htim7);
}

/******************************************************************************/
/* USB                                                                        */
/******************************************************************************/

void OTG_FS_IRQHandler(void)
{
  HAL_HCD_IRQHandler(&hhcd_USB_OTG_FS);
}
