#ifndef COM_SERVICE_H
#define COM_SERVICE_H
#include "com_types.h"
int com_service_init(void);
int com_configure(ComBus bus, const ComConfig *config);
int com_send(ComBus bus, const uint8_t *data, uint16_t len);
typedef enum { COM_OP_SEND, COM_OP_CONFIG, COM_OP_RESPONSE } ComOperation;
typedef struct { uint32_t ticket, status; ComOperation operation; } ComResult;
/* Nonzero ticket means admitted, not completed. One outstanding UI request per bus.
 * Results are retained outside the lossy display event queue. */
uint32_t com_request_config(ComBus bus, const ComConfig *config);
uint32_t com_request_send(ComBus bus, const uint8_t *data, uint16_t len);
uint32_t com_request_response(ComBus bus, const uint8_t *data, uint16_t len);
int com_result(ComBus bus, uint32_t ticket, ComResult *result);
#endif
