#ifndef WEBSERVER_H
#define WEBSERVER_H

#include "esp_http_server.h"

/**
 * Initializes the webserver.
 */
void webserver_init(void);

/**
 * Starts the webserver.
 */
void webserver_start(void);

/**
 * Stops the webserver.
 */
void webserver_stop(void);

#endif // WEBSERVER_H
