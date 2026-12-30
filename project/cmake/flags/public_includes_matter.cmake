
ameba_list_append(public_includes
    ${MATTER_API_DIR}
    ${MATTER_DIR}/common/atcmd
    ${MATTER_DIR}/common/file_system/kv
    ${MATTER_DIR}/common/lwip/api
    ${MATTER_DIR}/common/lwip/include
    ${MATTER_DIR}/common/port
    ${MATTER_DIR}/common/os
    ${MATTER_DIR}/common/include
    ${MATTER_DIR}/common/protobuf
    ${MATTER_DIR}/common/protobuf/nanopb
    ${MATTER_DIR}/common/mbedtls
    ${MATTER_DIR}/common/wifi

    ${BASEDIR}/component/at_cmd

    ${FREERTOS_DIR}/include/

    #lwip_default_hooks
    ${MATTER_DIR}/common/lwip/lwip_v2.1.2/port/realtek/include/
)

if(CONFIG_AMEBADPLUS)
if(CONFIG_AMEBARTOS_V1_1)
    ameba_list_append(public_includes
        ${FREERTOS_DIR}/portable/GCC/AmebaDplus_KM4/non_secure
        ${FREERTOS_DIR}/portable/GCC/AmebaDplus_KM4/secure
    )
else()
    ameba_list_append(public_includes
        ${FREERTOS_DIR}/portable/GCC/AmebaDplus_KM4
    )
endif()
elseif(CONFIG_AMEBALITE)
if(CONFIG_AMEBARTOS_V1_1)
    ameba_list_append(public_includes
        ${FREERTOS_DIR}/portable/GCC/AmebaLite_KM4/non_secure
        ${FREERTOS_DIR}/portable/GCC/AmebaLite_KM4/secure
    )
else()
    ameba_list_append(public_includes
        ${FREERTOS_DIR}/portable/GCC/AmebaLite_KM4
    )
endif()
elseif(CONFIG_AMEBASMART)
    ameba_list_append(public_includes
        ${FREERTOS_DIR}/portable/GCC/ARM_CA7
    )
    if(CONFIG_MATTER_SECURE_EN)
        ameba_list_append(public_includes
            ${BASEDIR}/component/soc/amebasmart/atf/plat/realtek/sheipa/include
            ${MATTER_DIR}/common/atf/include
        )
    endif()
elseif(CONFIG_AMEBAGREEN2)
    ameba_list_append(public_includes
        ${FREERTOS_DIR}/portable/GCC/AmebaGreen2_KM4
    )
elseif(CONFIG_RTL8720F)
    # ctx-rtos names the RTL8720F FreeRTOS port RTL8720F_KM55 while openharmony
    # names it RTL8720F_KM4; pick whichever the SDK provides.
    if(EXISTS ${FREERTOS_DIR}/portable/GCC/RTL8720F_KM55)
        ameba_list_append(public_includes
            ${FREERTOS_DIR}/portable/GCC/RTL8720F_KM55
        )
    else()
        ameba_list_append(public_includes
            ${FREERTOS_DIR}/portable/GCC/RTL8720F_KM4
        )
    endif()
endif()

if(CONFIG_BT_MATTER_ADAPTER)
    ameba_list_append(public_includes
        ${MATTER_DIR}/common/bluetooth/bt_matter_adapter
    )
endif()
if(CONFIG_BLE_MATTER_ADAPTER)
    ameba_list_append(public_includes
        ${MATTER_DIR}/common/bluetooth
        ${MATTER_DIR}/common/bluetooth/ble_matter_adapter_peripheral
        ${c_CMPT_BLUETOOTH_DIR}/example/ble_matter_adapter_peripheral
    )
endif()
