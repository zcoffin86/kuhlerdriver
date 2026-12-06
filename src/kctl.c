/*
 * Antec (ASETEK) Kuhler-920 Basic Driver [usermode] daemon?
 * Alpha Geek : alphageek@hotmail.com
 *
 * with code and libraries from: libusb-1.0 Daniel Drake (LGPL)
 *
*/

/*
    This file is part of Kuhler 920 Linux Driver Package.

    Kuhler 920 Linux Driver Package is free software: you can redistribute it and/or modify
    it under the terms of the GNU General Public License as published by
    the Free Software Foundation, either version 3 of the License, or
    (at your option) any later version.

    Kuhler Linux Driver Package is distributed in the hope that it will be useful,
    but WITHOUT ANY WARRANTY; without even the implied warranty of
    MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
    GNU General Public License for more details.

    You should have received a copy of the GNU General Public License
    along with Kuhler 920 Linux Driver Package.  If not, see <http://www.gnu.org/licenses/>.
*/

// *********************************************************************************************************//
// No warranties, expressed or implied, your mileage may vary, you might fry your cpu, your Kuhler, or both.//
// information taken from clean-room reverse engineering the USB packets from the Kuhler-920                //
// nothing taken from the Kuhler software directly                                                          //
// *********************************************************************************************************//


#include <errno.h>
#include <signal.h>
#include <string.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <sys/signal.h>
#include <semaphore.h>
#include <fcntl.h>

#include "/usr/include/libusb-1.0/libusb.h"

#include "../common/inc/kuhler_920.h"

// Globals
static struct libusb_device_handle *devh = NULL;

// Pointer - Since this is a permutable structure now
struct kuhler_data* kd_ptr;

struct control_packet* cp_ptr;
struct status_packet* sp_ptr;

struct control_packet cp;
struct status_packet sp;


//static int find_kuhler920(void)
static int find_kuhler920(int* kuhler_hw_version)
{
	// Open the Kuhler H20 - 920
	// Vendor ID : 2433 - ASETEK
	// Product ID : b111 - LC690 
	// Not an Exhaustive Check

	
	//devh = libusb_open_device_with_vid_pid(NULL, 0x2433, 0xb111);
	devh = libusb_open_device_with_vid_pid(NULL, KUHLER_920_USB_VID, KUHLER_920_USB_PID);
	if (devh != NULL) {
		*kuhler_hw_version = 1;
	}


	// Check for a V4 Kuhler
	if (devh == NULL) {
		devh = libusb_open_device_with_vid_pid(NULL,KUHLER_920_V4_USB_VID, KUHLER_920_V4_USB_PID);
		if (devh != NULL) {
			*kuhler_hw_version = 4;
		}
	} else {
	}

	return devh ? 0 : -EIO;
}

static int init_kuhler920(void)
{

	int r,r1;
	unsigned char status_var;
	unsigned char* status;
	status = &status_var;

	// This is the first initialization packet
	// it is expected that this returns a SHORT READ -32,0
	r = libusb_control_transfer(devh, 0x40, 0x00, 0xffff, 0x0000, "", 0, 0);
	//if (r == -32) {
	if (r == -9) {
	} else {
	}

	// 2nd Control Packet
	// This should return 0,32
        r = libusb_control_transfer(devh, 0x40, 0x02, 0x0002, 0x0000, "", 0, 0);
        //if (r < 0) {
        //        fprintf(stderr, "read hwstat error %d\n", r);
        //        return r;
        //}
        //if ((unsigned int) r < 1) {
        //        fprintf(stderr, "short read (%d)\n", r);
        //        return -1;
       // }

	//printf("hwstat reads %02x\n", *status);
	return r;
}

static int deinit_kuhler920(void) {
	int r;
	unsigned char status_var;
	unsigned char* status;
	status = &status_var;
	// This is expected to return a SHORT READ
        r = libusb_control_transfer(devh, 0x40, 0x02, 0x0004, 0x0000, "", 0, 200);
        if (r < 0) {
                fprintf(stderr, "read hwstat error %d\n", r);
                return r;
        }
        if ((unsigned int) r < 1) {
                //fprintf(stderr, "short read (%d)\n", r);
                return -1;
        }
	return 0;
}

int send_status_packet(int mode, struct kuhler_data* kd) {
//int libusb_bulk_transfer 	(struct libusb_device_handle*  	dev_handle,
//		unsigned char  	endpoint,
//		unsigned char *  	data,
//		int  	length,
//		int *  	transferred,
//		unsigned int  	timeout	 
//	) 	

	int dlength_real;
	int* dlength;
	dlength = &dlength_real;

	// ------------------------------
	// Lock the Hardware
	// ------------------------------
	//libusb_bulk_transfer(devh,0x02,kd->usb_status_packet[mode],0x20,dlength,200);
	libusb_bulk_transfer(devh,0x02,kd->usb_status_packet[mode],kd->usb_status_packet_length,dlength,200);

	// ------------------------------
	// unLock the Hardware
	// ------------------------------

	return 0;
}

void get_status_packet(struct status_packet* sp) {

	int dlength_real;
	int* dlength;

	dlength = &dlength_real;

	// Data is Stored Here, 32 Bytes	
	unsigned char data[0x20];
	// Pointer to data
	unsigned char* data_in;
	// Init Pointer
	data_in = data;

	// -----------------
	// Lock the Hardware
	// -----------------
	// Do the Transfer
	libusb_bulk_transfer (devh,0x82,data_in,0x20,dlength,1);
	//printf ("Sent Retr_Status : %i\n",*dlength);
	
	//  Construct the Status Packet
	sp->fan_rpm = (long int) data[0]*16*16 + data[1];
	sp->pump_rpm = (data[8]*16*16)+data[9];
	sp->liquid_temp = (double) data[10] + (double) data[14]/10;
	//sp->current_mode = (unsigned short int) data[22]; // V4 is "modeless" only operates on thresholds
}

int change_mode (int mode, struct kuhler_data* kd) {
	int dlength_real;
	int* dlength;
	dlength = &dlength_real;	// ptr to actual nums of bytes sent

	switch (mode) {
		case extreme : { 
	// ------------------------------
			// Lock the Hardware
	// ------------------------------
			//libusb_bulk_transfer(devh,0x02,kd->usb_mode_control_packet[extreme],0x20,dlength,0);
			libusb_bulk_transfer(devh,0x02,kd->usb_mode_control_packet[extreme],kd->usb_mode_control_packet_length,dlength,0);
			sleep(1);
			//libusb_bulk_transfer(devh,0x02,kd->usb_status_packet[extreme],0x20,dlength,0);
			libusb_bulk_transfer(devh,0x02,kd->usb_status_packet[extreme],kd->usb_status_packet_length,dlength,0);
	// ------------------------------
			// UnLock the Hardware
	// ------------------------------
			//sleep(1);
			break; 
		 	}
		case silent : { 
	// ------------------------------
			// Lock the Hardware
	// ------------------------------
			libusb_bulk_transfer(devh,0x02,kd->usb_mode_control_packet[silent],kd->usb_mode_control_packet_length,dlength,0);
			sleep(1); 
			libusb_bulk_transfer(devh,0x02,kd->usb_status_packet[silent],kd->usb_status_packet_length,dlength,0);
	// ------------------------------
			// UnLock the Hardware
	// ------------------------------
			//sleep(1);
			break; 
			}
		case custom :  {  
			// Lock the Hardware
			libusb_bulk_transfer(devh,0x02,kd->usb_mode_control_packet[custom],kd->usb_mode_control_packet_length,dlength,0);
			sleep(1);
			libusb_bulk_transfer(devh,0x02,kd->usb_status_packet[custom],kd->usb_status_packet_length,dlength,0);
	// ------------------------------
			// Lock the Hardware
	// ------------------------------
			//sleep(1);
			break; 
			}
		}
	//sleep(1);
return 0;
}

int change_led_color (uint8_t r,uint8_t g,uint8_t b,int mode, struct kuhler_data* kd) {
	kd->usb_status_packet[mode][1] = r;
	kd->usb_status_packet[mode][2] = g;
	kd->usb_status_packet[mode][3] = b;
	// Update Status Packet
	sp_ptr->led_r = r;
	sp_ptr->led_g = g;
	sp_ptr->led_b = b;
	return 0;
}

int change_temp_threshold (int ramp_start , int full_fan, struct kuhler_data* kd) {
// Only valid for Custom Mode
	kd->usb_mode_control_packet[custom][1] = ramp_start;
	kd->usb_mode_control_packet[custom][6] = full_fan - ramp_start;
	return 0;
}

int change_v4_temp_threshold (int liquid_temp, int fan_speed, struct kuhler_data* kd,int point,struct status_packet* sp) {
	// point must be in range 1..6
	// point 1 - only fan speed should change
	// point 6 - fixed - dont touch it!
	        sp->v4ft[point].liquid_temp = liquid_temp;	
	        sp->v4ft[point].fan_speed = fan_speed;	
		kd->usb_mode_control_packet[custom][point+2] = sp->v4ft[point].liquid_temp; 
		kd->usb_mode_control_packet[custom][point+7] = sp->v4ft[point].fan_speed;
	// ie: p1 = bype 3
	// p5 = byte 8 
}



int main(int argc, char** argv)
{



struct kuhler_data	kd1;
int kuhler_hw_version = -1;

// MUTEX Lock
		

	int c;
	int debug_level;
	int update_thread_enable = 1;

        while ((c = getopt(argc,argv,"d:hn")) != -1) {
                switch (c) {
                        case 'h' :
				exit(0);
                                break;
			case 'd' :
				debug_level = 1;
				break;
			case 'n' :
				update_thread_enable = 0;			
				break;
			default :
				debug_level = 0;
			}
	}

	// Init Log Factiity
	// EMERG,ALRT,CRIT,ERR,WARNING,NOTICE,INFO,DEBUG
	if (debug_level == 1) {
		printf ("Debug Mode Enabled!\n");
	} else {
	}

	int pidd = fork();
		if (pidd != 0) {
		printf ("Entering Daemon Mode and Exiting \n\n");
		exit (0);
	} 


	// Init kd/sp/cp ptrs
	kd_ptr = &kd1;
	sp_ptr = &sp;
	cp_ptr = &cp;
	int r;	
	r = libusb_init(NULL);
	if (r < 0) {
		fprintf(stderr, "Kuhlerd : failed to initialise libusb\n");
		exit(1);
	}

	r = find_kuhler920(&kuhler_hw_version);

	kd_ptr->kuhler_version = kuhler_hw_version;
	cp_ptr->kuhler_version = kuhler_hw_version;

	if (r < 0) {
		fprintf(stderr, "Kuhlerd : Could not find/open device\n");
		exit(1);
	}

	r = libusb_claim_interface(devh, 0);
	if (r < 0) {
		fprintf(stderr, "Kuhlerd : usb_claim_interface error %d\n", r);
		exit(1);
	}

	printf("Kuhlerd : claimed interface\n");

	printf("Kuhlerd : Sending Init Packet\n");
	r = init_kuhler920();
	printf("Kuhlerd : Init Packet Sent, returned with status %d \n",r);	
	//init_signals();

	int i=0;
	int current_mode = silent;

	// V4 initialization
	if (kuhler_hw_version == 1) {
		kd1.usb_mode_control_packet[silent] = (char[0x20]) silent_mode_control;
		kd1.usb_mode_control_packet[extreme] = (char[0x20]) extreme_mode_control;
		kd1.usb_mode_control_packet[custom] = (char[0x20]) custom_mode_control;
		kd1.usb_mode_control_packet_length = 0x20;

		kd1.usb_status_packet[silent] = (char[0x20]) silent_status_control;
		kd1.usb_status_packet[extreme] = (char[0x20]) extreme_status_control;
		kd1.usb_status_packet[custom]  = (char[0x20]) custom_status_control;
		kd1.usb_status_packet_length = 0x20;
	} else {
                kd1.usb_mode_control_packet[silent] = (char[14]) v4_silent_mode_control;
                kd1.usb_mode_control_packet[extreme] = (char[14]) v4_extreme_mode_control;
                kd1.usb_mode_control_packet[custom] = (char[14]) v4_custom_mode_control;
                kd1.usb_mode_control_packet_length = 14;
                kd1.usb_status_packet[silent] = (char[18]) v4_silent_status_control;
                kd1.usb_status_packet[extreme] = (char[18]) v4_extreme_status_control;
                kd1.usb_status_packet[custom]  = (char[18]) v4_custom_status_control;
                kd1.usb_status_packet_length = 18;
	}


	// Initialize Shared Memory For Safety
	cp_ptr->mode = silent;
	cp_ptr->cmd = 0;
	cp_ptr->led_r = (uint8_t) 0;
	cp_ptr->led_g = (uint8_t) 0;
	cp_ptr->led_b = (uint8_t) 0;
	cp_ptr->start_temp = 40;
	cp_ptr->full_temp = 55;

	change_mode(silent,kd_ptr);
	get_status_packet(sp_ptr);
}
