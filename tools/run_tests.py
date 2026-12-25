"""Native regression tests with HAL/RTOS doubles; does not emulate physical buses."""
from pathlib import Path
import subprocess
root=Path(__file__).resolve().parents[1]
out=root/'build-check';out.mkdir(exist_ok=True)
tests={
 'log':(['tests/log_mocks','Core/Inc'],['tests/test_log.c','Core/APP/debug_log.c']),
 'service':(['tests/mocks','Core/Inc','Core/APP'],['tests/test_service.c','Core/APP/com_parse.c','Core/APP/com_service.c']),
 'uart':(['tests/uart_mocks','tests/mocks','Core/Inc','Core/BSP/usart'],['tests/test_uart.c','Core/BSP/usart/BSP_USART.c']),
 'can':(['tests/can_mocks','tests/mocks','Core/Inc','Core/BSP/BSP_CAN'],['tests/test_can.c','Core/BSP/BSP_CAN/bsp_can.c']),
 'spi':(['tests/spi_mocks','tests/mocks','Core/Inc','Core/BSP/BSP_SPI'],['tests/test_spi.c','Core/BSP/BSP_SPI/bsp_spi.c']),
 'i2c':(['tests/i2c_mocks','tests/mocks','Core/Inc','Core/BSP/BSP_I2C'],['tests/test_i2c.c','Core/BSP/BSP_I2C/bsp_i2c.c'])
}
for name,(incs,sources) in tests.items():
 exe=out/f'test_{name}.exe'
 subprocess.run(['gcc','-std=c99','-Wall','-Wextra','-Werror','-Wno-misleading-indentation',*['-I'+i for i in incs],*sources,'-o',str(exe)],cwd=root,check=True)
 subprocess.run([str(exe)],cwd=root,check=True,timeout=20)
 print(name+': PASS',flush=True)
