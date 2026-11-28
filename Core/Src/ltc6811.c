#include "ltc6811.h"

// Stores a function pointer, not a response buffer or a function result.
static ltc6811_transport_fn active_transport = NULL;

void ltc6811_set_transport(ltc6811_transport_fn transport)
{
    active_transport = transport;
}

static uint16_t pec15_calc(const uint8_t *data, size_t length)
{
    uint16_t remainder = 0x0010;
    // 15- bit Cyclic Redunanacy with 0x4599 as the generative polynomial 

    for (size_t i = 0; i < length; i++) {
        remainder ^= (uint16_t)data[i] << 7;

        for (unsigned int bit = 0; bit < 8; bit++) {
            if ((remainder & 0x4000) != 0) {
                remainder = (uint16_t)((remainder << 1) ^ 0x4599);
            } else {
                remainder = (uint16_t)(remainder << 1);
            }

            remainder &= 0x7FFF;
        }
    }

    return (uint16_t)(remainder << 1);
}



bool ltc6811_build_command(
    uint16_t command,
    uint8_t *packet,
    size_t packet_capacity
){  
    if (packet == NULL || packet_capacity < 4){
        return false; 
    };
     
    // constructing the the commands 
    
    packet[0] = (uint8_t) (command >> 8);
    packet[1] = (uint8_t) command;

    // Calculate the PED and attach to the payload
    uint16_t pec = pec15_calc(packet, 2);
    
    packet[2] = (uint8_t) (pec >> 8);
    packet[3] = (uint8_t) pec;

    return true;
 
}

ltc6811_status_t ltc6811_transfer(
    const uint8_t *command_packet,
    size_t command_length,
    uint8_t *response,
    size_t response_capacity,
    size_t expected_response_length, 
    size_t *received_length, 
    uint32_t timeout_ms
){
    if (received_length == NULL){
        return LTC6811_INVALID_ARG;
    }
    
    *received_length = 0; 

    if (command_length != 4 || timeout_ms <= 0 ){
        return LTC6811_INVALID_ARG;
    }

    if (command_packet == NULL || response == NULL){
        return LTC6811_INVALID_ARG;
    }

    if (expected_response_length > response_capacity || expected_response_length == 0){
        return LTC6811_INVALID_ARG;
    }
    
    if (active_transport == NULL) {
        return LTC6811_NOT_CONFIGURED;
    }

    // Call the selected implementation with the caller's buffers and limits.
    return active_transport(
        command_packet,
        command_length,
        response,
        response_capacity,
        expected_response_length,
        received_length,
        timeout_ms);

    
}
