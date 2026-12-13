#include "packet.h"
#include "usart.h"

Command *commands; // Create a list of function pointers. Take list of 8 bit characters
uint8_t commandsLength;
Board recAddr;

/**
 * Populate the commands in the file. The index of the command processed in the packet is equivalent to the position
 * in the array. If the command is in the 0 position, it corresponds to a 0 in the command.
 * Errors:
 * -1 corresponds to the desired command list having no length.
 * @param des_commandLength The length of the command list
 * @param des_commands The list of desired commands in the form of a Command typedef.
 * @return Returns status.
 */
uint8_t packetInit(Board des_recAddr, uint8_t des_commandLength, Command des_commands[]) {
    if(des_commands == NULL) {
        return -1;
    }
    commandsLength = des_commandLength;
    commands = des_commands;
    recAddr = des_recAddr;
    return 0;
}


/**
 * Parse a packet, make sure it was intended for this board, and call the requested command method with the parameters from the packet.

 * Return Codes: 
 *  1: Packet destination not this board
 * -1: Packet length of 0
 * -2: Invalid Command Recieved
 * @param packet Array of packet bytes
 * @param length Length of packet
 * @return Returns status.
 */
int8_t parsePacket(Command *desiredCommand, char *packet, size_t length) {
    *desiredCommand = NULL;
    if(length == 0) {
        return -1; 
    }

    Board address = (Board)(packet[0] >> 6);
    char uartBuff[50];
    sprintf(uartBuff, "Board Addr: %d\r\n", (packet[0] >> 6));
    HAL_UART_Transmit(&huart2, (uint8_t *) uartBuff, 14 + length, HAL_MAX_DELAY);
    if (address != recAddr) {
        return -3;
    }
    uint8_t command = packet[0] & 0x3f;

    if(command >= commandsLength) {
        return -2;
    }
    // Command is saved to the passed pointer. Parameters are not returned as this method should be called after sending
    // an ack packet. Parameters are passed via the packet struct, just pass the pointer incremented by 1.
    // Ex: desiredCommand(packet + 1) <- Ignore the packet with the address/desired command.
    *desiredCommand = commands[command];
    return command;
}

uint8_t createPacket(uint8_t *packet, Board dest, uint8_t command, uint8_t *payload, uint8_t payload_size) {
	packet[0] = (dest << 6) | command;
    memcpy(packet + 1, payload, payload_size);
    char bits[9];

    for (uint8_t i = 0; i < 1 + payload_size; i++) {
        for (int bit = 7; bit >= 0; bit--) {
            bits[7 - bit] = (packet[i] & (1u << bit)) ? '1' : '0';
        }
        bits[8] = ' ';

        HAL_UART_Transmit(&huart2, (uint8_t *)bits, sizeof bits, HAL_MAX_DELAY);
    }

    char newline[] = "\r\n";
    HAL_UART_Transmit(&huart2, (uint8_t *)newline, 2, HAL_MAX_DELAY);
    return 1 + payload_size;
}
