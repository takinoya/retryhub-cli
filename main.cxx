// Copyright (c) 2024 Sakae Ohtaki<niagara.ta.ki.no@gmail.com>
// 
// This software is provided 'as-is', without any express or implied warranty.
// In no event will the authors be held liable for any damages arising from the use of this software.
// 
// Permission is granted to anyone to use this software for any purpose,
// including commercial applications, and to alter it and redistribute it
// freely, subject to the following restrictions:
// 
//    1. The origin of this software must not be misrepresented; you must not
//       claim that you wrote the original software. If you use this software
//       in a product, an acknowledgment in the product documentation would be
//       appreciated but is not required.
// 
//    2. Altered source versions must be plainly marked as such, and must not be
//       misrepresented as being the original software.
// 
//    3. This notice may not be removed or altered from any source distribution.

//! @file main.cpp
//! @brief main function & CLI parser part of ReTryHubCLI
//! @author Sakae Ohtaki<niagara.ta.ki.no@gmail.com>
//!
#include <string>
#include <vector>
#include <iostream>
//#include <bit> //!< ToDo : Support native endian detection(C++20 std::endian)
#include <errno.h>
//#include <stdio.h>

// LIBUSB 1.0.x
//#include <libusb.h>
#include <libusb-1.0/libusb.h>

// PT2 SDK API Header file
//#include "MchpUSBInterface.h"

//! Note
//!   This string set correctly only on _release_ branch.
//!   Do not change on any development branch.
#define VERSION_STRING "version x.y.z (non releasable version)"

//! @fn
//!
int print_usage(int retcode)
{
    std::cout << "retryhubcli : Command line interface to control ReTRYHUB." << std::endl;
    std::cout << "  Synopsys:" << std::endl;
    std::cout << "    retryhubcli [Options] list : List up active ReTRYHUB devices." << std::endl;
    std::cout << "    retryhubcli [Options] status : Print port status of ReTRYHUB." << std::endl;
    std::cout << "    retryhubcli [Options] on <port_number>  : Turn on required port (1..4)." << std::endl;
    std::cout << "    retryhubcli [Options] off <port_number> : Turn off required port (1..4)." << std::endl;
    std::cout << "    retryhubcli [Options] all-on  : Turn on all port" << std::endl;
    std::cout << "    retryhubcli [Options] all-off : Turn off all port" << std::endl;
    std::cout << "    retryhubcli help : Show help message." << std::endl;
    std::cout << "  " << std::endl;
    std::cout << "  Options:" << std::endl;
    std::cout << "    -h, --help" << std::endl;
    std::cout << "      Show help message and exit." << std::endl;
    std::cout << "    -s <iSerial>, --iSerial <iSerial>" << std::endl;
    std::cout << "      Set target HUB's iSerial when multiple ReTRYHUB are available on system." << std::endl;
    std::cout << "      You can confirm/determine <iSerial> using 'retryhubcli list' command." << std::endl;
    std::cout << "    -v" << std::endl;
    std::cout << "      Run with verbose(debug) message." << std::endl;
    std::cout << "    -V, --version" << std::endl;
    std::cout << "      Show version string and exit." << std::endl;
    std::cout << std::endl;
    return retcode;
}

int print_version()
{
    std::cout << VERSION_STRING << std::endl;
    return 0;
}

struct argument_proparty_t {
    bool verbose;
    bool help_requested;
    bool version_requested;
    std::string iSerial;
} argProp = {
    .verbose = false,
    .help_requested = false,
    .version_requested = false,
    .iSerial = "",
};

//! @brief Parsing command argument options
//!
void parse_args(std::vector<std::string>& args)
{
    int i = 1;
    while (i < (int)args.size() ) {
        if ((args[i] == "-h") || (args[i] == "--help")) {
            argProp.help_requested = true;
            args.erase(args.begin() + i);
            if (argProp.verbose) {
                std::cout << "# [Verb:Args] Detect help option" << std::endl;
                std::cout << "# [Verb:Args] Next arg : " << args[i] << std::endl;
            }
            continue;
        }
        if (args[i] == "-v") {
            argProp.verbose = true;
            args.erase(args.begin() + i);
            if (argProp.verbose) {
                std::cout << "# [Verb:Args] Detect verbose option" << std::endl;
                std::cout << "# [Verb:Args] Next arg : " << args[i] << std::endl;
            }
            continue;
        }
        if ((args[i] == "-V") || (args[i] == "--version")) {
            argProp.version_requested = true;
            args.erase(args.begin() + i);
            if (argProp.verbose) {
                std::cout << "# [Verb:Args] Detect version option" << std::endl;
                std::cout << "# [Verb:Args] Next arg : " << args[i] << std::endl;
            }
            continue;
        }
        if ((args[i] == "-s") || (args[i] == "--iSerial")) {
            argProp.iSerial = args[i+1];
            // !?!?Bug: following line was not worked unexpectedly !?!?
            //args.erase(args.begin() + i, args.begin() + (i + 1));
            args.erase(args.begin() + i); // Workaround : Erase "-s"
            args.erase(args.begin() + i); // Workaround : Erase <iSerial>
            if (argProp.verbose) {
                std::cout << "# [Verb:Args] Detect iSerial : " << argProp.iSerial << std::endl;
                std::cout << "# [Verb:Args] Next arg : " << args[i] << std::endl;
            }
            continue;
        }
        i++;
    }
}

//! @bries ReTRYHUB control class
//!
//! Note to GPIO pin control
//! +------+----------+-----+---------+
//! | PORT | Control  | Pin | PIO Num |
//! +------+----------+-----+---------+
//! | 1    | PRT_CTL1 | 36  | 17      |
//! | 2    | PRT_CTL2 | 35  | 18      |
//! | 3    | PRT_CTL3 | 34  | 19      |
//! | 4    | PRT_CTL4 | 32  | 20      |
//! +------+----------+-----+---------+
//!
//! - ReTRYHUB uses only 32,34,35,36 pin.
//!   - MchpUsbConfigureGPIO does not have actual operation to these pins. We can ignore it.
//!
class ReTRYHUB {
  // Class constants
  public:
    static constexpr uint16_t RETRYHUB_VID       = 0x0424; //!< Microchip (SMSC)
    static constexpr uint16_t RETRYHUB_SSHUB_PID = 0x5744; //!< Super-Speed HUB side
    static constexpr uint16_t RETRYHUB_HCTRL_PID = 0x2740; //!< Hub Controller side
    static constexpr uint16_t RETRYHUB_HSHUB_PID = 0x2744; //!< USB2 HUB side

    static constexpr int CTRL_TIMEOUT = (5*1000); //!< 5sec = 5000 milliseconds

    static constexpr uint8_t CMD_SET_MEM_TYPE = 0x0A;
    static constexpr uint8_t MEMTYPE_XDATA = 0x00;

    static constexpr uint16_t PIO32_DIR_ADDR = 0x0830; //!< USB5744 Register address
    static constexpr uint16_t PIO32_OUT_ADDR = 0x0834;
    static constexpr uint16_t PIO32_IN_ADDR  = 0x0838;
    static constexpr uint16_t PIO32_INP_EN_ADDR  = 0x0880;
    static constexpr uint16_t PORT_SEL1  = 0x3C00;
    static constexpr uint16_t PORT_SEL2  = 0x3C04;
    static constexpr uint16_t PORT_SEL3  = 0x3C08;
    static constexpr uint16_t PORT_SEL4  = 0x3C0C;
    static constexpr uint16_t OCS_SEL1  = 0x3C20;
    static constexpr uint16_t OCS_SEL2  = 0x3C24;
    static constexpr uint16_t OCS_SEL3  = 0x3C28;
    static constexpr uint16_t OCS_SEL4  = 0x3C2C;

  // Methods
  public:
    void set_verbose_mode()
    {
        this->verbose_mode = true;
    }

    void clear_verbose_mode()
    {
        this->verbose_mode = false;
    }

    int init_instance()
    {
        if (this->verbose_mode) {
            std::cout << "# [Verb:" << __func__ << "] doing." << std::endl;
        }

        retryhub_list_entry_t hub_entry;
        int cnt = 0;
        int ret = 0;

        if (this->verbose_mode) {
            std::cout << "# [Verb:" << __func__ << "] >>> do init_instance() ." << std::endl;
        }

        if (libusb_init(NULL) ) {
            std::cout << "!?!? libusb_init() error !?!?" << std::endl;
            return EIO;
        }

        cnt = (int)libusb_get_device_list(NULL, &this->devs);
        if (0 > cnt) {
            std::cout << "!?!? No USB device found(" << std::dec << cnt << ")." << std::endl;
            return ENODEV;
        }

        for (int i = 0; i < cnt; i++) {
            hub_entry.devs_index = i;
            hub_entry.iSerial_text = "";
            if (libusb_get_device_descriptor(this->devs[i], &hub_entry.desc) ) {
                std::cout << "# [Warn] libusb_get_device_descriptor : error ." << std::endl;
                std::cout << "#        Skip this usb-device[" << std::dec << i << "]." << std::endl;
                continue;
            }
            if ((ReTRYHUB::RETRYHUB_VID == hub_entry.desc.idVendor) && (ReTRYHUB::RETRYHUB_HCTRL_PID == hub_entry.desc.idProduct)) {
                if (this->verbose_mode) {
                    std::cout << "# [Verb:" << __func__ << "] >>> VID:PID matched" << std::endl;
                }
                // Fix up iSerial
                ret = this->get_iSerial_text(hub_entry);
                if (ret != 0) {
                    std::cout << "# [Warn:" << __func__ << "] Could not fix up iSerial. Try to use dummy ID." << std::endl;
                }
                if (hub_entry.iSerial_text == "") {
                        if (this->verbose_mode) {
                            std::cout << "# [Verb:" << __func__ << "] >>> Apply dummy iSerial." << std::endl;
                        }
                        hub_entry.iSerial_text =  "__USB5744_index_";
                        hub_entry.iSerial_text += std::to_string(i);
                        hub_entry.iSerial_text += "__";
                }
                // Entry
                this->hub_vect.push_back(hub_entry);
            }
        }
        //libusb_free_device_list(devs, 1);
        //libusb_exit(NULL);
        return 0;
    }

    void print_hub_list()
    {
        if (this->verbose_mode) {
            std::cout << "# [Verb:" << __func__ << "] doing." << std::endl;
        }

        if (this->hub_vect.size() == 0) {
            std::cout << "!?!? No ReTRYHUB found." << std::endl;
        }
        else {
            int idx = 0;
            for (auto it = this->hub_vect.begin(); it != this->hub_vect.end(); it++) {
                std::cout << "[" << std::dec << idx << "] iSerial=" << it->iSerial_text << std::endl;
                idx++;
            }
        }
    }

    int connect(std::string &iSerial_text)
    {
        if (this->verbose_mode) {
            std::cout << "# [Verb:" << __func__ << "] doing." << std::endl;
        }

        int ret = -1;

        if (this->hub_vect.size() == 0) {
        	std::cout << "# [Warn] ReTRYHUB is not found in connection list." << std::endl;
        }
        else if (iSerial_text == "") {
            std::cout << "# -s <iSerial> not specified. Use 1st HUB" << std::endl;
            if (this->verbose_mode) {
                std::cout << "# [Verb:" << __func__ << "] >>> Confirm hub_vect[0] before libusb_open() :" << std::endl;
                std::cout << "#\t.devs_index = " << std::hex << this->hub_vect[0].devs_index << std::endl;
                std::cout << "#\t.iSerial_text = " << std::hex << this->hub_vect[0].iSerial_text << std::endl;
            }
            ret = libusb_open(this->devs[this->hub_vect[0].devs_index], &this->devHdl_p);
            if (ret != 0) {
                std::cout << "!?!? libusb_open() returns error : " << std::dec << ret << std::endl;
                return EIO;
            }
            this->connected = true;
            return 0;
        }
        else {
            if (this->verbose_mode) {
                std::cout << "# [Verb:" << __func__ << "] >>> target iSerial = " << iSerial_text << std::endl;
            }
            for (auto it = this->hub_vect.begin(); it != this->hub_vect.end(); it++) {
                if (it->iSerial_text == iSerial_text) {
                    std::cout << "# iSerial matched : " << iSerial_text << std::endl;
                    if (this->verbose_mode) {
                        std::cout << "# [Verb:" << __func__ << "] >>> Confirm hub_vect before libusb_open() :" << std::endl;
                        std::cout << "#\t.devs_index = " << std::hex << it->devs_index << std::endl;
                        std::cout << "#\t.iSerial_text = " << std::hex << it->iSerial_text << std::endl;
                    }
                    ret = libusb_open(this->devs[it->devs_index], &this->devHdl_p);
                    if (ret != 0) {
                        std::cout << "!?!? libusb_open() returns error : " << std::dec << ret << std::endl;
                        return EIO;
                    }
                    this->connected = true;
                    return 0;
                }
                else {
                    if (this->verbose_mode) {
                        std::cout << "# [Verb:" << __func__ << "] >>> iSerial not matched. Continue." << std::endl;
                        continue;
                    }
                }
            }
        }
        return ENODEV;
    }

    void disconnect() {
        if (this->verbose_mode) {
            std::cout << "# [Verb:" << __func__ << "] doing." << std::endl;
        }
        if (this->connected) {
            libusb_close(this->devHdl_p);
            libusb_free_device_list(this->devs, 1);
            libusb_exit(NULL);
            this->connected = false;
        }
    }

    void port_configure()
    {
        if (this->verbose_mode) {
            std::cout << "# [Verb:" << __func__ << "] doing." << std::endl;
        }

        int ret;
        uint8_t tmpU8 = 0x00;

        // Port1
        ret = this->usb5744_register_write(PORT_SEL1, 1, &tmpU8);
        if (this->verbose_mode) {
            std::cout << "# [Verb:" << __func__ << "] >>> PORT_SEL1 wrote : ret = " << std::dec << ret << std::endl;
        }
        ret = this->usb5744_register_write(OCS_SEL1, 1, &tmpU8);
        if (this->verbose_mode) {
            std::cout << "# [Verb:" << __func__ << "] >>> OCS_SEL1 wrote : ret = " << std::dec << ret << std::endl;
        }

        // Port2
        ret = this->usb5744_register_write(PORT_SEL2, 1, &tmpU8);
        if (this->verbose_mode) {
            std::cout << "# [Verb:" << __func__ << "] >>> PORT_SEL2 wrote : ret = " << std::dec << ret << std::endl;
        }
        ret = this->usb5744_register_write(OCS_SEL2, 1, &tmpU8);
        if (this->verbose_mode) {
            std::cout << "# [Verb:" << __func__ << "] >>> OCS_SEL2 wrote : ret = " << std::dec << ret << std::endl;
        }

        // Port3
        ret = this->usb5744_register_write(PORT_SEL3, 1, &tmpU8);
        if (this->verbose_mode) {
            std::cout << "# [Verb:" << __func__ << "] >>> PORT_SEL3 wrote : ret = " << std::dec << ret << std::endl;
        }
        ret = this->usb5744_register_write(OCS_SEL3, 1, &tmpU8);
        if (this->verbose_mode) {
            std::cout << "# [Verb:" << __func__ << "] >>> OCS_SEL3 wrote : ret = " << std::dec << ret << std::endl;
        }

        // Port4
        ret = this->usb5744_register_write(PORT_SEL4, 1, &tmpU8);
        if (this->verbose_mode) {
            std::cout << "# [Verb:" << __func__ << "] >>> PORT_SEL4 wrote : ret = " << std::dec << ret << std::endl;
        }
        ret = this->usb5744_register_write(OCS_SEL4, 1, &tmpU8);
        if (this->verbose_mode) {
            std::cout << "# [Verb:" << __func__ << "] >>> OCS_SEL4 wrote : ret = " << std::dec << ret << std::endl;
        }

        // Port direction
        uint32_t mask = this->convert_endian_uint32(
            (1<<17) | (1<<18) | (1<<19) | (1<<20)
        );
        uint32_t buff4byte;

        ret = usb5744_register_read(PIO32_DIR_ADDR, 4, (uint8_t*)&buff4byte);
        if (ret < 4) {
            std::cout << "!?!? PIO32_DIR : Read error" << std::endl;
        }
        if (this->verbose_mode) {
            std::cout << "# [Verb:" << __func__ << "] >>> PIO32_DIR = 0x" << std::hex << buff4byte << std::endl;
        }
        buff4byte |= mask;
        ret = usb5744_register_write(PIO32_DIR_ADDR, 4, (uint8_t*)&buff4byte);
        if (ret < 4) {
            std::cout << "!?!? PIO32_DIR : Write error" << std::endl;
        }

        // Port input enable
        ret = usb5744_register_read(PIO32_INP_EN_ADDR, 4, (uint8_t*)&buff4byte);
        if (ret < 4) {
            std::cout << "!?!? PIO32_INP_EN : Read error" << std::endl;
        }
        if (this->verbose_mode) {
            std::cout << "# [Verb:" << __func__ << "] >>> PIO32_INP_EN = 0x" << std::hex << buff4byte << std::endl;
        }
        buff4byte &= ~mask;
        ret = usb5744_register_write(PIO32_INP_EN_ADDR, 4, (uint8_t*)&buff4byte);
        if (ret < 4) {
            std::cout << "!?!? PIO32_INP_EN : Write error" << std::endl;
        }
    }

    int port_switch(std::vector<int>& port_to_on, std::vector<int>& port_to_off)
    {
        if (! this->connected) {
            std::cout << "!?!? Any ReTRYHUB is not connected." << std::endl;
            return EINVAL;
        }

        uint32_t buff4byte;
        uint32_t gpioOnMask = 0;
        uint32_t gpioOffMask = 0;

        // Make bit mask
        for (auto it=port_to_on.begin(); it != port_to_on.end(); it++) {
            int pin_num = convert_portnum_to_pionum(*it);
            gpioOnMask |= 1 << pin_num;
        }
        for (auto it=port_to_off.begin(); it != port_to_off.end(); it++) {
            int pin_num = convert_portnum_to_pionum(*it);
            gpioOffMask |= 1 << pin_num;
        }
        // Do read-modify-write
        int ret = this->usb5744_register_read(PIO32_OUT_ADDR, 4, (uint8_t *)&buff4byte);
        if (ret <= 0) {
            std::cout << "!?!? PIO32_OUT : Read error(" << std::dec << ret << ")" << std::endl;
        }
        if (this->verbose_mode) {
            std::cout << "# [Verb:" << __func__ << "] >>> PIO32_OUT_ADDR(Raw) = 0x" << std::hex << buff4byte << std::endl;
        }
        buff4byte = convert_endian_uint32(buff4byte); //!< ToDo : Support native endian detection
        buff4byte |= gpioOnMask;
        buff4byte &= ~gpioOffMask;
        buff4byte = convert_endian_uint32(buff4byte); //!< ToDo : Support native endian detection

        ret = this->usb5744_register_write(PIO32_OUT_ADDR, 4, (uint8_t *)&buff4byte);
        if (ret < 4) {
            std::cout << "!?!? PIO32_OUT : write error(" << ret << ")" << std::endl;
        }

        return ret;
    }

    int port_status()
    {
        if (! this->connected) {
            std::cout << "!?!? Any ReTRYHUB is not connected." << std::endl;
            return EINVAL;
        }
        uint32_t buff4byte = 0;

        int ret = this->usb5744_register_read(PIO32_OUT_ADDR, 4, (uint8_t *)&buff4byte);
        if (ret < 0) {
            std::cout << std::dec;
            std::cout << __func__ << " : !?!? PIO32_OUT_ADDR read error(" << ret << ")" << std::endl;
            return ret;
        }
        if (this->verbose_mode) {
            std::cout << "# [Verb:" << __func__ << "] >>> PIO32_OUT_ADDR(Raw) : 0x" << std::hex << buff4byte << std::endl;
        }
        buff4byte = convert_endian_uint32(buff4byte); //!< ToDo : Support native endian detection
        if (this->verbose_mode) {
            std::cout << "# [Verb:" << __func__ << "] >>> converted reg = 0x" << std::hex << buff4byte << std::endl;
        }
        std::vector<int> portnum_vec = {1, 2, 3, 4};
        for (auto it=portnum_vec.begin(); it != portnum_vec.end(); it++) {
            if (buff4byte & (1 << this->convert_portnum_to_pionum(*it))) {
                std::cout << std::dec << *it << ":On,";
            } else {
                std::cout << std::dec << *it << ":Off,";
            }
        }
        std::cout << std::endl;
        return 0;
    }

  //
  // Internal data structure
  //
  private:
    libusb_device** devs;
    libusb_device_handle* devHdl_p;
    bool connected = false;
    bool verbose_mode = false;
    struct retryhub_list_entry_t {
        int devs_index;
        libusb_device_descriptor desc; //!< keep descriptor information for debug
        libusb_device_descriptor parent_desc; //!< keep parent information for debug
        std::string iSerial_text;
    };
    std::vector<retryhub_list_entry_t> hub_vect;

  //
  // Internal methods
  //
    int convert_portnum_to_pionum(int portnum) {
        int pio_num = -1;
        switch (portnum) {
            case 1: //!< Port 1
                pio_num = 17;
                break;
            case 2: //!< Port 2
                pio_num = 18;
                break;
            case 3:
                pio_num = 19;
                break;
            case 4:
                pio_num = 20;
                break;
        }
        return pio_num;
    }

    int convert_pionum_to_portnum(int pionum) {
        int port_num = -1;
        switch (pionum) {
            case 17: //!< Port 1
                port_num = 1;
                break;
            case 18: //!< Port 2
                port_num = 2;
                break;
            case 19:
                port_num = 3;
                break;
            case 20:
                port_num = 4;
                break;
        }
        return port_num;
    }

    uint32_t convert_endian_uint32(uint32_t w)
    {
        return (w << 24) | ((w & 0xFF00) << 8) | ((w & 0xFF0000) >> 8) | ((w & 0xFF000000) >> 24);
    }

    int get_iSerial_text(retryhub_list_entry_t& hub_entry)
    {
        libusb_device_handle* devHdl_p;
        unsigned char cstr_buff[512];
        int ret;

        if (hub_entry.desc.iSerialNumber == 0) {
            std::cout << "# [Warn:" << __func__ << "] iSerialNumber is not set in this HCE. Try to use parent's one." << std::endl;
            if (libusb_get_parent(this->devs[hub_entry.devs_index]) != NULL) {
                if (libusb_get_device_descriptor(libusb_get_parent(this->devs[hub_entry.devs_index]), &hub_entry.parent_desc)) {
                    std::cout << "# [Warn:" << __func__ << "] Fail to get parent descriptor." << std::endl;
                    return EIO;
                }
                ret = libusb_open(libusb_get_parent(this->devs[hub_entry.devs_index]), &devHdl_p);
                if (ret != 0) {
                    std::cout << "# [Warn:" << __func__ << "] Fail to parent's libusb_open()." << std::endl;
                    return EIO;
                }
                else {
                    libusb_get_string_descriptor_ascii(devHdl_p, hub_entry.parent_desc.iSerialNumber, cstr_buff, sizeof(cstr_buff));
                    libusb_close(devHdl_p);
                }
            }
            else {
                std::cout << "# [Warn:" << __func__ << "] No parent device." << std::endl;
                return EIO;
            }
        }
        else {
            ret = libusb_open(this->devs[hub_entry.devs_index], &devHdl_p);
            if (ret != 0) {
                std::cout << "# [Warn:" << __func__ << "] Fail to libusb_open()." << std::endl;
                return EIO;
            }
            else {
                libusb_get_string_descriptor_ascii(devHdl_p, hub_entry.desc.iSerialNumber, cstr_buff, sizeof(cstr_buff));
                libusb_close(devHdl_p);
            }
        }
        hub_entry.iSerial_text = (char*)cstr_buff;
        if (this->verbose_mode) {
            std::cout << "# [Verb:" << __func__ << "] >>> iSerial = " << hub_entry.iSerial_text << std::endl;
        }
        return 0;
    }

    int usb5744_register_read(uint16_t regAddr, uint16_t len, uint8_t* buff_p )
    {
        /*** Strange workaround derived from LIBPT2 for USB57X4 *****************************************************/
        int ret = libusb_control_transfer(this->devHdl_p, 0x41, CMD_SET_MEM_TYPE, MEMTYPE_XDATA, 0, 0, 0, CTRL_TIMEOUT);
        if (this->verbose_mode) {
            std::cout << "# [Verb:" << __func__ << "] >>> (1st) libusb_control_transfer returns " << std::dec << ret << std::endl;
        }
        /************************************************************************************************************/

        // Derived from LIBPT2 usb_HCE_read_data
        ret = libusb_control_transfer(this->devHdl_p, 0x41, CMD_SET_MEM_TYPE, MEMTYPE_XDATA, 0, 0, 0, CTRL_TIMEOUT);
        if (this->verbose_mode) {
            std::cout << "# [Verb:" << __func__ << "] >>> (2nd) libusb_control_transfer returns " << std::dec << ret << std::endl;
        }
        ret = libusb_control_transfer(this->devHdl_p,
                                    LIBUSB_ENDPOINT_IN | LIBUSB_REQUEST_TYPE_VENDOR | LIBUSB_RECIPIENT_INTERFACE,
                                    0x04,    // byRequest
                                    regAddr, // wValue,
                                    0,       // wIndex,
                                    buff_p,  // byBuffer,
                                    len,     // wLength,
                                    CTRL_TIMEOUT
                                );
        if (this->verbose_mode) {
            std::cout << "# [Verb:" << __func__ << "] >>> (3rd:body) libusb_control_transfer returns " << std::dec << ret << std::endl;
        }
        return ret;
    }

    int usb5744_register_write(uint16_t regAddr, uint16_t len, uint8_t* buff_p)
    {
        /*** Strange workaround derived from LIBPT2 for USB57X4 *****************************************************/
        int ret = libusb_control_transfer(this->devHdl_p, 0x41, CMD_SET_MEM_TYPE, MEMTYPE_XDATA, 0, 0, 0, CTRL_TIMEOUT);
        if (this->verbose_mode) {
            std::cout << "# [Verb:" << __func__ << "] >>> (1st) libusb_control_transfer returns " << std::dec << ret << std::endl;
        }
        /************************************************************************************************************/

        ret = libusb_control_transfer(this->devHdl_p, 0x41, CMD_SET_MEM_TYPE, MEMTYPE_XDATA, 0, 0, 0, CTRL_TIMEOUT);
        if (this->verbose_mode) {
            std::cout << "# [Verb:" << __func__ << "] >>> (2nd) libusb_control_transfer returns " << std::dec << ret << std::endl;
        }
        ret = libusb_control_transfer(this->devHdl_p,
                                    LIBUSB_ENDPOINT_OUT | LIBUSB_REQUEST_TYPE_VENDOR | LIBUSB_RECIPIENT_INTERFACE,
                                    0x03,    // byRequest
                                    regAddr, // wValue
                                    0,       // wIndex
                                    buff_p,  // byBuffer
                                    len,     // wLength
                                    CTRL_TIMEOUT
                                );
        if (this->verbose_mode) {
            std::cout << "# [Verb:" << __func__ << "] >>> (3rd:body) libusb_control_transfer returns " << std::dec << ret << std::endl;
        }
        return ret;
    }
};

//! @brief Body of "list" subcommand
//!
int do_list_subcommand(ReTRYHUB &hub)
{
    if (argProp.verbose) {
        std::cout << "# [Verb:" << __func__ << "] doing." << std::endl;
    }
    hub.print_hub_list();
    return 0;
}

//! @brief Body of "status" subcommand
//!
int do_status_subcommand(ReTRYHUB &hub, std::vector<std::string>& args)
{
    if (argProp.verbose) {
        std::cout << "# [Verb:" << __func__ << "] doing." << std::endl;
    }
    return hub.port_status();
}

//! @brief Body of "on" subcommand
//!
int do_on_subcommand(ReTRYHUB &hub, std::vector<std::string>& args)
{
    if (argProp.verbose) {
        std::cout << "# [Verb:" << __func__ << "] doing." << std::endl;
    }

    int port_num = 0;
    std::vector<int> port_to_on;
    std::vector<int> port_to_off;

    if (argProp.verbose) {
        std::cout << "# [Verb:" << __func__ << "] doing." << std::endl;
    }

    if (args.size() < 3) {
        std::cout << "!?!? Too few arguments !?!?" << std::endl;
        return print_usage(EINVAL);
    }
    try {
        port_num = std::stoi(args[2]);
    }
    catch (const std::invalid_argument& e) {
        std::cout << "!?!? Invalid port_num !?!?" << std::endl;
        return print_usage(EINVAL);
    }
    catch (const std::out_of_range& e) {
        std::cout << "!?!? port_num : out_of_range !?!?" << std::endl;
        return print_usage(EINVAL);
    }
    if ((port_num < 1) || (4 < port_num)) {
        std::cout << "!?!? port_num : out_of_range !?!?" << std::endl;
        return print_usage(EINVAL);
    }
    port_to_on.push_back(port_num);
    return hub.port_switch(port_to_on, port_to_off);
}

//! @brief Body of "off" subcommand
//!
int do_off_subcommand(ReTRYHUB &hub, std::vector<std::string>& args)
{
    if (argProp.verbose) {
        std::cout << "# [Verb:" << __func__ << "] doing." << std::endl;
    }

    int port_num = 0;
    std::vector<int> port_to_on;
    std::vector<int> port_to_off;

    if (args.size() < 3) {
        std::cout << "!?!? Too few arguments !?!?" << std::endl;
        return print_usage(EINVAL);
    }
    try {
        port_num = std::stoi(args[2]);
    }
    catch (const std::invalid_argument& e) {
        std::cout << "!?!? Invalid port_num !?!?" << std::endl;
        return print_usage(EINVAL);
    }
    catch (const std::out_of_range& e) {
        std::cout << "!?!? port_num : out_of_range in convert !?!?" << std::endl;
        return print_usage(EINVAL);
    }
    if ((port_num < 1) || (4 < port_num)) {
        std::cout << "!?!? port_num : out_of_range !?!?" << std::endl;
        return print_usage(EINVAL);
    }
    port_to_off.push_back(port_num);
    return hub.port_switch(port_to_on, port_to_off);
}

//! @brief Body of "all-on" subcommand
//!
int do_all_on_subcommand(ReTRYHUB &hub)
{
    if (argProp.verbose) {
        std::cout << "# [Verb:" << __func__ << "] doing." << std::endl;
    }

    std::vector<int> port_to_on = {1, 2, 3, 4};
    std::vector<int> port_to_off;
    return hub.port_switch(port_to_on, port_to_off);
}

//! @brief Body of "all-off" subcommand
//!
int do_all_off_subcommand(ReTRYHUB &hub)
{
    if (argProp.verbose) {
        std::cout << "# [Verb:" << __func__ << "] doing." << std::endl;
    }

    std::vector<int> port_to_on;
    std::vector<int> port_to_off = {1, 2, 3, 4};
    return hub.port_switch(port_to_on, port_to_off);
}

//! @brief main function
//!
int main(int argc, char* argv[])
{
    if (argc < 2) {
        return print_usage(EINVAL);
    }

    std::vector<std::string> args(argv, argv + argc);
    parse_args(args);
    // Do subcommand which not required ReTRYHUB instance.
    if ((args[1] == "help") || argProp.help_requested) return print_usage(0);
    if ((args[1] == "version") || argProp.version_requested) return print_version();

    // Create & connect hub instance
    ReTRYHUB hub;
    if (argProp.verbose) {
        hub.set_verbose_mode();
    }
    int ret = hub.init_instance();
    if (ret) {
        std::cout << "!?!? Could not initialize LIBUSB relatives : returned (" << ret << ")" << std::endl;
        return ret;
    }
    // list subcommand not use connection. So do here.
    if (args[1] == "list") return do_list_subcommand(hub);

    // Other subcommans need connection
    ret = hub.connect(argProp.iSerial);
    if (ret) {
        std::cout << "!?!? Could not connect to any ReTRYHUB (" << ret << ")" << std::endl;
        return ret;
    }
    hub.port_configure();

    // Do subcommand which need ReTRYHUB instance
    if      (args[1] == "status")  ret = do_status_subcommand(hub, args);
    else if (args[1] == "on")      ret = do_on_subcommand(hub, args);
    else if (args[1] == "off")     ret = do_off_subcommand(hub, args);
    else if (args[1] == "all-on")  ret = do_all_on_subcommand(hub);
    else if (args[1] == "all-off") ret = do_all_off_subcommand(hub);
    else {
        std::cout << "!?!? Unknown subcommand (" << args[1] << ") !?!?" << std::endl;
        return print_usage(ENOTSUP);
    }
    hub.disconnect();
    return ret;
}
