/*
 *    This module is a confidential and proprietary property of RealTek and
 *    possession or use of this module requires written permission of RealTek.
 *
 *    Copyright(c) 2025, Realtek Semiconductor Corporation. All rights reserved.
 *
 *    Licensed under the Apache License, Version 2.0 (the "License");
 *    you may not use this file except in compliance with the License.
 *    You may obtain a copy of the License at
 *
 *        http://www.apache.org/licenses/LICENSE-2.0
 *
 *    Unless required by applicable law or agreed to in writing, software
 *    distributed under the License is distributed on an "AS IS" BASIS,
 *    WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 *    See the License for the specific language governing permissions and
 *    limitations under the License.
 */
#ifndef _RTK_MATTER_UTILS_H_
#define _RTK_MATTER_UTILS_H_

#ifdef __cplusplus
extern "C" {
#endif

/******************************************************
 *               Factory Data Structure
 ******************************************************/

#if defined(CONFIG_ENABLE_AMEBA_FACTORY_DATA) && CONFIG_ENABLE_AMEBA_FACTORY_DATA
#define FACTORY_DATA_STRING_SIZE   68
#define FACTORY_DATA_CERT_SIZE     602
#define FACTORY_DATA_VERIFIER_SIZE 256
#else
#define FACTORY_DATA_STRING_SIZE   1
#define FACTORY_DATA_CERT_SIZE     1
#define FACTORY_DATA_VERIFIER_SIZE 1
#endif

typedef struct {
    uint8_t value[FACTORY_DATA_STRING_SIZE];
    size_t len;
} FactoryDataString;

typedef struct {
    uint8_t value[FACTORY_DATA_CERT_SIZE];
    size_t len;
} CertDataString;

typedef struct {
    uint8_t value[FACTORY_DATA_VERIFIER_SIZE];
    size_t len;
} VerifierDataString;

typedef struct {
    int passcode;
    int discriminator;
    int spake2_it;
    FactoryDataString spake2_salt;
    VerifierDataString spake2_verifier;
} CommissionableData;

typedef struct {
    CertDataString dac_cert;
    FactoryDataString dac_key;
    CertDataString pai_cert;
    CertDataString cd;
} DeviceAttestationCredentials;

typedef struct {
    int vendor_id;
    FactoryDataString vendor_name;
    int product_id;
    FactoryDataString product_name;
    int hw_ver;
    FactoryDataString hw_ver_string;
    FactoryDataString mfg_date;
    FactoryDataString serial_num;
    FactoryDataString rd_id_uid;
} DeviceInstanceInfo;

typedef struct {
    CommissionableData cdata;
    DeviceAttestationCredentials dac;
    DeviceInstanceInfo dii;
} FactoryData;

/******************************************************
 *               Factory Data Functions
 ******************************************************/

/**
 * @brief  Read FactoryData from Flash.
 * @param[out]  buffer: Pointer to the factorydata read from Flash.
 * @param[out]  pfactorydata_len: Length of the factorydata.
 * @returns  0 on success, -1 otherwise.
 */
int32_t ReadFactory(uint8_t *buffer, uint16_t *pfactorydata_len);

/**
 * @brief  Decode FactoryData from Flash.
 * @param[in]  buffer: Pointer that contains the factorydata.
 * @param[out]  fdp: Pointer to the decoded factorydata.
 * @param[in]  data_len: Length of the factorydata.
 * @returns  1 on success, -1 otherwise.
 */
int32_t DecodeFactory(uint8_t *buffer, FactoryData *fdp, uint16_t data_len);

#if CONFIG_ENABLE_AMEBA_OTP

/******************************************************
 *               OTP Data Functions
 ******************************************************/

/**
 * @brief  Read data from OTP.
 * @param[in]  addr: Address of the OTP.
 * @param[out]  data: Pointer to the data read from the OTP.
 * @param[in]  length: Length of the OTP data.
 * @returns  Total bytes read, -1 if failed.
 */
int32_t ReadFromOtp(uint32_t addr, uint8_t *data, uint8_t length);

/**
 * @brief  Write data to OTP.
 * @param[in]  addr: Address of the OTP.
 * @param[in]  data: Pointer to the data to be written to the OTP.
 * @param[in]  length: Length of the OTP data.
 * @returns  Total bytes written, -1 if failed.
 */
int32_t WriteToOtp(uint32_t addr, uint8_t *data, uint8_t length);

/**
 * @brief  Read DAC Private Key from the OTP.
 * @param[out]  dacPrivateKey: Pointer to the DAC Private Key read from the OTP.
 * @returns  Total bytes read, -1 if failed.
 */
int32_t ReadDacPrivateKeyFromOtp(uint8_t *dacPrivateKey);

/**
 * @brief  Write DAC Private Key to the OTP.
 * @param[in]  dacPrivateKey: Pointer to the DAC Private Key to be written to the OTP.
 * @returns  Total bytes written, -1 if failed.
 */
int32_t WriteDacPrivateKeyToOtp(uint8_t *dacPrivateKey);

#endif

#if defined(CONFIG_MATTER_SECURE) && CONFIG_MATTER_SECURE
#include <mbedtls/ecp.h>

/******************************************************
 *               Matter Key Type
 ******************************************************/

typedef enum {
    MATTER_DACKEY_KEY_TYPE = 0,
    MATTER_OPKEY_KEY_TYPE,
} matter_key_type;

/******************************************************
 *               Matter Crypto Variables
 ******************************************************/

#define MATTER_PUBLIC_KEY_SIZE          65
#define MATTER_DAC_PRIVATE_KEY_LENGTH   32
#define MATTER_SHA256_HASH_LENGTH       32
#define MATTER_P256_FE_LENGTH           32

/******************************************************
 *               Matter Crypto Error Codes
 ******************************************************/

#define MATTER_ERROR_WELL_UNINITIALIZED 0x1C
#define MATTER_NOT_IMPLEMENTED          0x2D
#define MATTER_INVALID_ARGUMENT         0x2F
#define MATTER_ERROR_INTERNAL           0xAC

/******************************************************
 *               Matter Crypto Functions
 ******************************************************/

/**
 * @brief  Calculate the SHA-256 hash for a message (msg) and sign it using ECDSA,
 *         afterwards return the resulting signature (signature).
 * @param[in]  msg: Pointer to the message to be signed.
 * @param[in]  msg_size: Size of the message.
 * @param[out]  signature: Pointer to the buffer where the signature will be stored.
 * @returns  0 on success, negative value otherwise.
 */
int matter_ecdsa_sign_msg(const unsigned char *msg, size_t msg_size, unsigned char *signature);

/**
 * @brief Generate a Certificate Signing Request (CSR) for a CASE Session using the Operational Keypair.
 * @param[out]  out_csr: Pointer to the buffer where the CSR will be stored.
 * @param[in,out]  csr_length: On input, specifies the size of the out_csr buffer.
 *                             On output, returns the length of the generated CSR.
 * @return  The length of the generated CSR on success, negative value otherwise.
 */
size_t matter_gen_new_csr(uint8_t *out_csr, size_t csr_length);

/**
 * @brief Retrieves the public key of the Operational Keypair.
 * @param[out] pubkey: Pointer to the buffer where the public key will be written.
 * @param[in] pubkey_size: Size of the pubkey.
 * Returns:  0 on success, negative value otherwise.
 */
int matter_get_publickey(uint8_t *pubkey, size_t pubkey_size);

/**
 * @brief  Initialize Device Attestation Certificate (DAC) keypair and
 *         calculate the SHA-256 hash for a message (msg) and sign it using ECDSA,
 *         afterwards return the resulting signature (signature).
 * @param[in]  pub_buf: DAC public key extracted from certificate.
 * @param[in]  pub_size: Size of DAC public key.
 * @param[in]  msg: Pointer to the message to be signed.
 * @param[in]  msg_size: Size of the message.
 * @param[out]  signature: Pointer to the buffer where the signature will be stored.
 * @returns  0 on success, negative value otherwise.
 */
int matter_get_signature(uint8_t *pub_buf, size_t pub_size, const unsigned char *msg, size_t msg_size, unsigned char *signature);

/**
 * @brief Serializes the Operational Keypair.
 * @param[out] output_buf: Pointer to the buffer where the serialized data will be written.
 * @param[out] output_size: Size of the output buffer.
 * @returns  0 on success, negative value otherwise.
 */
int matter_serialize(uint8_t *output_buf, size_t output_size);

/**
 * @brief Prepare Operational Keypair.
 * @param[in]  buf: DAC keypair retrieved from NVS.
 * @param[in]  size: Size of DAC keypair.
 * @returns  0 on success, negative value otherwise.
 */
int matter_deserialize(uint8_t *buf, size_t size);

/**
 * @brief Print secure heap status.
 */
void matter_check_secure_heap_status(void);

#endif /* configENABLE_TRUSTZONE */

#ifdef __cplusplus
}
#endif

#endif /* _RTK_MATTER_UTILS_H_ */
