//stack: 1ffffc00 to 1ffffd00
//heap: 1ffffd01 to 20000c00 maybe
#include "MKL05Z4.h"
#include "lib.h"
#include <stdio.h>
#include <stdlib.h>
#include "Exercise12_C.h"

#define BUFF_SIZE 64
#define gets(buf) GetStringSB(buf, BUFF_SIZE)
#define disable_interrupts __asm("CPSID   I");
#define enable_interrupts __asm("CPSIE   I");
#define set_pendsv *(uint32_t volatile*)0xE000ED04 |= (0x1 << 28); //set pensdvset on interrupt control regisrter

uint8_t* tmp_sp;

#include <stdlib.h>
#include <stdint.h>

typedef struct thread_t{
    uint8_t                 ID;
    uint8_t*                sp;
    size_t                  stack_size;
    struct thread_t*        next;
    struct thread_t*        prev;
    uint8_t                 stack[];
}thread_t;

thread_t* current_thread;
thread_t* tail_thread;
uint8_t tasks_running = 0;

void scheduler_enqueue(thread_t* thread){
    thread->next = tail_thread;
    tail_thread->prev = thread;
    tail_thread = thread;

    tasks_running++;
}

void scheduler_dequeue(thread_t* thread){
    if(thread->prev != NULL)
        thread->prev->next = thread->next;

    thread->prev = NULL;
    thread->next = NULL;
    tasks_running--;
}

void kill(thread_t* thread) { scheduler_dequeue(thread); }

// uart buffer
char buffer[BUFF_SIZE];

void scheduler_step(){
	thread_t* tmp = current_thread;
	if(current_thread->next != NULL)
		current_thread = current_thread->next;
}

//program for testing, it's just fizzbuzz
void prog(){
	char str[10];
	//puts("enter to start\r\n");
	//gets(buffer);
	for(char i=0; i<100; i++){
		if(i%3==0)
			puts("fizz");
		if(i%5==0)
			puts("buzz");
		if(i%5 && i%3)
			puts(citoa(i, str, 10));
		puts("\r\n");
	}
}

void set_systick(){
	*(uint32_t volatile*)0xE000E010 = 0x0; //disable systick temporarily
	//*(uint32_t volatile*)0xE000E014 = 0x75300; //set reload val SYST_RVR to 480k clock cycles (0.01 seconds)
	*(uint32_t volatile*)0xE000E014 = 0x5b8d800;
	*(uint32_t volatile*)0xE000E018 = 0x0; //reset systick current value register 
	*(uint32_t volatile *)0xE000ED20 = ((*(uint32_t volatile *)0xE000ED20) & 0x00FFFFFF) | 0x40000000; //clear systick priority and set it to 64
	*(uint32_t volatile*)0xE000E010 = 0x7; //set systick to use processor clock, trigger interrupt upon reaching 0, and re-enable 
}

void SysTick_Handler(){ set_pendsv; }

void PendSV_Handler() {
	disable_interrupts;
	if(current_thread == NULL)
		__ASM("WFI");
//	if(current_thread != NULL){
//		tmp_sp = (*ready[0]).sp;
//		__ASM("LDR	R6,=current_sp");
//		__ASM("LDR	R7,[R6]");	
//		__ASM("STR	SP,[R7,#0X0]");

//		scheduler_step();

//		tmp_sp = (*ready[0]).sp;
//		__ASM("LDR	R6,=tmp_sp");
//		__ASM("LDR	SP,R6");
//	}
	enable_interrupts;
}

int thread_start(void (*process), size_t stack_size){
	disable_interrupts;

	thread_t t = {.ID = tasks_running+1, .stack_size = stack_size};

	uint32_t* sp = (uint32_t*)&(t.stack[t.stack_size]);
	*(sp--) = (1<<24);
	*(sp--) = (uint32_t)process;

	for(char i=0; i<13; i++)
		*(sp--) = 0;
	*sp = 0xABCDEF;

	t.sp = &(t.stack[t.stack_size-14]);
	scheduler_enqueue(&t);
	
	enable_interrupts;
	return 0;
}

void init(){
	disable_interrupts;
	Init_UART0_IRQ();
	*(uint32_t volatile*)0xE000ED20 |= (0x1 << 16); //set system handler priority register 3 PRI_14 (PendSV) to lowest 
	set_systick();
	enable_interrupts
}

int main (void) {
	init();
	while(1)
		prog();
}