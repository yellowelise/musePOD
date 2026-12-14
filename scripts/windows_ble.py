"""Windows GATT transport. Only the encrypted Muse provisioning protocol crosses stdio."""
import asyncio, sys, uuid
from winrt.windows.devices.bluetooth.advertisement import BluetoothLEAdvertisementPublisher, BluetoothLEManufacturerData
from winrt.windows.devices.bluetooth.genericattributeprofile import (
    GattServiceProvider, GattServiceProviderAdvertisingParameters,
    GattCharacteristicProperties as Props, GattLocalCharacteristicParameters, GattWriteOption)
from winrt.windows.storage.streams import DataWriter, DataReader

SERVICE = '7fdd3d1c-38ea-46cf-8b46-314ecf5f240c'
RX = '4d593029-28a2-4a6e-a1f0-3c2d5e8f9b01'
TX = 'd75dc4ca-7b2b-4e9c-8f0a-1d2e3f4a5b6c'

def buffer(data):
    writer=DataWriter()
    writer.write_bytes(data)
    return writer.detach_buffer()

async def main():
    loop=asyncio.get_running_loop()
    result=await GattServiceProvider.create_async(uuid.UUID(SERVICE))
    if not result.service_provider: raise RuntimeError(result.error)
    provider=result.service_provider
    async def characteristic(uid,flags):
        params=GattLocalCharacteristicParameters()
        params.characteristic_properties=flags
        result=await provider.service.create_characteristic_async(uuid.UUID(uid),params)
        if not result.characteristic: raise RuntimeError(result.error)
        return result.characteristic
    rx=await characteristic(RX,Props.WRITE|Props.WRITE_WITHOUT_RESPONSE)
    tx=await characteristic(TX,Props.READ|Props.NOTIFY)
    last=b''
    async def handle(args,defer,write):
        try:
            request=await args.get_request_async()
            if not request: return
            if len(tx.subscribed_clients)!=1 or tx.subscribed_clients[0].session.device_id.id!=args.session.device_id.id:
                request.respond_with_protocol_error(8)
                return
            if write:
                data=bytearray(request.value.length)
                DataReader.from_buffer(request.value).read_bytes(data)
                if request.option==GattWriteOption.WRITE_WITH_RESPONSE: request.respond()
                print('rx',args.session.max_pdu_size,data.hex(),flush=True)
            else: request.respond_with_value(buffer(last))
        finally: defer.complete()
    def event(write):
        def callback(sender,args):
            future=asyncio.run_coroutine_threadsafe(handle(args,args.get_deferral(),write),loop)
            future.add_done_callback(lambda f:f.result())
        return callback
    rx.add_write_requested(event(True))
    tx.add_read_requested(event(False))
    tx.add_subscribed_clients_changed(lambda sender,args: print('clients',len(sender.subscribed_clients),flush=True))
    if '--test' in sys.argv:
        print('GATT OK',buffer(b'abc').length)
        return
    params=GattServiceProviderAdvertisingParameters()
    params.is_connectable=True
    params.is_discoverable=True
    # Windows owns the GATT advertisement. Request the SDK setup flag through
    # a publisher as well. Windows controls whether the packets are combined.
    flags=BluetoothLEAdvertisementPublisher()
    flags.advertisement.manufacturer_data.append(BluetoothLEManufacturerData(0xffff,buffer(b"\x00")))
    provider.start_advertising(params)
    flags.start()
    try:
        await asyncio.sleep(.8)
        print('status',int(provider.advertisement_status),int(flags.status),flush=True)
        while True:
            line=await asyncio.to_thread(sys.stdin.readline)
            if not line or line.strip()=='stop': break
            if len(tx.subscribed_clients)!=1: continue
            last=bytes.fromhex(line)
            await tx.notify_value_async(buffer(last),tx.subscribed_clients[0])
    finally:
        flags.stop()
        provider.stop_advertising()

asyncio.run(main())
