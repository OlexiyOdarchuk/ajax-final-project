/* MCP3008 10-bit ADC (SPI). */
#ifndef IOGW_DRIVERS_MCP3008_H
#define IOGW_DRIVERS_MCP3008_H

int mcp3008_read(int channel, int *raw); /* 0 or -1 */

#endif
