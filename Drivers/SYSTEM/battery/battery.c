#include "battery.h"


//查询 BAT 信息
void Search_BatInfo(int boxid, uint8_t mode)
{
	const uint8_t tower28id[]	= {0x01, 0x03, 0x03, 0xE8, 0x00, 0x0E, 0x44, 0x7E};
	const uint8_t tower26id[]	= {0x01, 0x03, 0x03, 0xE8, 0x00, 0x0D, 0x04, 0x7F};
	const uint8_t toweranalog[]	= {0x01, 0x03, 0x00, 0x00, 0x00, 0x1D, 0x85, 0xC3};
	const uint8_t towerstate[] 	= {0x01, 0x01, 0x00, 0x00, 0x00, 0x34, 0x3D, 0xDD};
	
	const uint8_t smanalog[]	= {0xDD, 0xA5, 0x03, 0x00, 0xFF, 0xFD, 0x77};
	const uint8_t smcell[] 		= {0xDD, 0xA5, 0x04, 0x00, 0xFF, 0xFC, 0x77};
	
	switch (mode)
	{
		case tower_28id:
			Send_Box_Data(boxid, tower28id, 8);
			break;
		
		case tower_26id:
			Send_Box_Data(boxid, tower26id, 8);
			break;
		
		case tower_analog:
			Send_Box_Data(boxid, toweranalog, 8);
			break;
			
		case tower_state:
			Send_Box_Data(boxid, towerstate, 8);			
			break;
		
		case sm_analog:
			Send_Box_Data(boxid, smanalog, 7);
			break;
			
		case sm_cell:
			Send_Box_Data(boxid, smcell, 7);			
			break;

		default:
			break;
	}

}
































