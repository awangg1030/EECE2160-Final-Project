#include "MMap.h"

#define H2F_LW_REGS_BASE ( 0xfc000000 )
#define H2F_LW_REGS_SPAN ( 0x04000000 )
#define PWM_PHYS_START   ( 0xff200000 )

#define START_OFFSET (PWM_PHYS_START - H2F_LW_REGS_BASE)

MMap::MMap() {
	m_fd = -1;
	m_virtual_base = MAP_FAILED;
	map(H2F_LW_REGS_BASE, H2F_LW_REGS_SPAN);
}

MMap::~MMap(){
	unmap();
}

/**
 * An internal method that uses mmap to establish a device memory mapping.
 * If an error occurs is prints a message to stderr and returns false.
 * @param addr_base - The base physical address of the device to map
 * @param addr_span - The number of bytes to map, from addr_base
 * @return true if mapping created successfully, else false
 */
bool MMap::map(uint32_t addr_base, uint32_t addr_span) {
	
	bool bSuccess = false;
	int fd;
	void *virtual_base;
	m_addr_span = addr_span;

	unmap();

	if ( ( fd = open( "/dev/mem", ( O_RDWR | O_SYNC ) ) ) == -1 ) {
		fprintf(stderr, "ERROR: could not open \"/dev/mem\"...\n");
	} else {
		virtual_base = mmap( NULL, addr_span, ( PROT_READ | PROT_WRITE ), MAP_SHARED, fd, addr_base );
		if ( virtual_base == MAP_FAILED ) {
			fprintf(stderr, "ERROR: mmap() failed...\n");
			close( fd );
		} else {
			bSuccess = true;
			m_fd = fd;
			m_virtual_base = virtual_base;
		}
	}
	return bSuccess;
}

/**
 * An internal method that is used to remove an existing mapping;
 * this is also be used during initialization to ensure the physical
 * addresses are not already mapped.
 */
void MMap::unmap() {
	
	if (m_virtual_base != MAP_FAILED){
		if( munmap( m_virtual_base, m_addr_span ) != 0 ) 
			fprintf(stderr, "ERROR: munmap() failed...\n" );
		m_virtual_base = MAP_FAILED;	
		close( m_fd );
		m_fd = -1;
	}	
}

/**
 * @return true if the mapping has been established succesfully, else false
 */
bool MMap::isMapped() {
	return (m_virtual_base != MAP_FAILED) && (m_fd != -1);
}

/**
 * @return a virtual pointer to the first register of the given motor,
 * which is (PWM_PHYS_START - H2F_LW_REGS_BASE) bytes above m_virtual_base,
 * plus that motor's byte offset from motor_offsets.
 * Callers must check that motorId is less than MMAP_NUM_MOTORS first.
 */
uint32_t* MMap::getMotorStart(int motorId) {
	char* tmp = (char*)m_virtual_base;
	tmp = tmp + START_OFFSET + motor_offsets[motorId];
	return (uint32_t*)tmp;
}

/**
 * Writes a 32-bit value into a motor's memory mapped register.
 * 
 * Looks up the motor's relative device offset
 * (see hps_0.h for definitions of device offsets
 *  - e.g., PWM_17 has offset 0x0, PWM_0 has offset 0x110),
 * then writes the given register index within that device.
 * @param motorId - The motor Id (0 to MMAP_NUM_MOTORS-1)
 * @param regOffset - Which 32-bit register in a motor's address range you want to write.
 * @param value - The 32-bit unsigned value to write to the register.
 * @return bool - true if the write happened, false if the mapping doesn't exist
 * or motorId is out of range.
 */
bool MMap::Motor_Reg32_Write(uint32_t motorId, uint32_t regOffset, uint32_t value) {
	if (m_virtual_base == MAP_FAILED)
		return false;
	if (motorId >= MMAP_NUM_MOTORS)
		return false;
	volatile uint32_t* ptr = getMotorStart(motorId) + regOffset;
	*ptr = value;
	return true;
}

/**
 * See MMap::Motor_Reg32_Write for documentation on how motorId and regOffset
 * should be interpreted. This performs a read operation of a register
 * and returns the value as an unsigned 32-bit integer.
 * @param motorId - The motor Id (0 to MMAP_NUM_MOTORS-1)
 * @param regOffset - Which 32-bit register in a motor's address range you want to read.
 * @return uint32_t - the value returned by the device register, zero extended as necessary to 32 bits.
 * returns 0 if the mapping does not exist or motorId is out of range.
 */
uint32_t MMap::Motor_Reg32_Read(uint32_t motorId, uint32_t regOffset) {
	if (m_virtual_base == MAP_FAILED)
		return 0;
	if (motorId >= MMAP_NUM_MOTORS)
		return 0;
	volatile uint32_t* ptr = getMotorStart(motorId) + regOffset;
	return *ptr;
}

/**
 * Writes a 32-bit value into a register of a device that isn't a motor,
 * such as the RC receiver capture (rc_pwm_in) or the laser PIO (laser_pio).
 * @param deviceBase - The device's *_BASE macro from hps_0.h (e.g. LASER_PIO_BASE)
 * @param regOffset - Which 32-bit register in the device's address range you want to write.
 * @param value - The 32-bit unsigned value to write to the register.
 * @return bool - true if the mapping currently exists and can be used, else false.
 */
bool MMap::Reg32_Write(uint32_t deviceBase, uint32_t regOffset, uint32_t value) {
	if (m_virtual_base == MAP_FAILED)
		return false;
	volatile uint32_t* ptr = (uint32_t*)((char*)m_virtual_base + START_OFFSET + deviceBase) + regOffset;
	*ptr = value;
	return true;
}

/**
 * Reads a 32-bit register of a device that isn't a motor.
 * See MMap::Reg32_Write for how deviceBase and regOffset are interpreted.
 * @param deviceBase - The device's *_BASE macro from hps_0.h (e.g. RC_PWM_IN_BASE)
 * @param regOffset - Which 32-bit register in the device's address range you want to read.
 * @return uint32_t - the value of the register, or 0 if the mapping does not exist.
 */
uint32_t MMap::Reg32_Read(uint32_t deviceBase, uint32_t regOffset) {
	if (m_virtual_base == MAP_FAILED)
		return 0;
	volatile uint32_t* ptr = (uint32_t*)((char*)m_virtual_base + START_OFFSET + deviceBase) + regOffset;
	return *ptr;
}