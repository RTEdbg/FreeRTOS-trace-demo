/*
 * @file:  test.h
 * @brief: Common macros and definitions for the FreeRTOS trace test.
 */

#ifndef INCLUDE_TEST_H_
#define INCLUDE_TEST_H_

#include "rtedbg.h"
#include <trace_test_fmt.h>

#define TEST_INFO(text) RTE_STRING(MSGN_TEST_INFO, F_TEST, text)

#define TEST_POINT RTE_MSG0(MSG0_TEST_POINT, F_TEST)

#endif /* INCLUDE_TEST_H_ */
