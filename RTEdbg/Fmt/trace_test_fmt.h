#ifndef RTE_TRACE_TEST_FMT_H
#define RTE_TRACE_TEST_FMT_H

/* @file: "trace_test.h" */
/* @author: Branko Premzel  */

// FILTER(F_TEST, "Test messages")

// MSG1_KERNEL_ERROR "Kernel_error() called from address 0x%08X"
// >RTOS_ERRORS "%N %t Kernel_error() called from address 0x%08X\n"

// MSGN_TEST_INFO ""
// >>RTOS_MAIN "****** [%s] ******\n"

// MSG0_TEST_POINT "*****(.)*****"

// MSG1_STACK_OVERFLOW_IN_TASK ""
// >>RTOS_MAIN "STACK OVERFLOW in task: %s\n"
// >RTOS_ERRORS "%N %t STACK OVERFLOW in task: %s\n"

// MSG0_MALLOC_FAILED ""
// >>RTOS_MAIN "MALLOC FAILED\n"
// >RTOS_ERRORS "%N %t MALLOC FAILED\n"

// MSG1_TSK1_SENT_TO_QUEUE "Tsk1: Sent %lu to queue"

// MSG1_TSK1_COUNTER "Tsk1: Doing work, counter = %lu"

// MSG1_TSK2_RECEIVED_FROM_QUEUE "Tsk2: Received %lu from queue"

// MSG1_TSK3_EXECUTING_CYCLE "Tsk3: Executing cycle %lu"

// FILTER(F_ANALOG, "Analog Demo")

// MSG0_START_ANALOG ""

// OUT_FILE(SIN_COS, "sin_cos.csv", "w", "MSG_No;Signal1;Signal2;Calc_time[us]\n")

// MSG2_ANALOG_DEMO "%|Sin|g, %|Cos|g, %[t-MSG0_START_ANALOG](*1e6)|Time used to calculate sin/cos [us]|g us"
// >SIN_COS "%[N]u;%g;%g; %[t-MSG0_START_ANALOG](*1e6)g\n"
// >RTOS_TIMING "a signal1=%g"
// >RTOS_TIMING "a signal2=%g"
// >RTOS_TIMING "a calcTime[us]=%[t-MSG0_START_ANALOG](*1e6)g"

#endif
