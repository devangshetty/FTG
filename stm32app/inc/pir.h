/**
 * @file pir.h
 * 
 * The interface to setup the callback functionality for the PIR sensor
 */

#ifndef __PIR_H_
#define __PIR_H_

/**
 * Sets up the PIR sensor and registers the callback to execute when on an
 * interrupt. The pins for the PIR need to be defined in the device tree. The
 * pin the PIR uses to interrupt needs to have the alias `pir0`. The function
 * given here, will be execute within the interrupt handler. This function
 * should be called in the main function before it starts infinite looping.
 * 
 * @param callback_function     The callback to execute when the PIR triggers
 *      The interrupt.
 * @return  0 on success, a negative error value on error
 */
int setup_pir( void (* callback_function)(void) );

#endif