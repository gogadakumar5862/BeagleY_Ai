import asyncio
from dbus_next.aio import MessageBus
from dbus_next import Variant, BusType
from dbus_next.service import ServiceInterface, method, dbus_property, signal

ADAPTER = 'hci0'  # Change if using a different interface

BLUEZ_SERVICE = 'org.bluez'
ADVERTISING_MANAGER_IFACE = 'org.bluez.LEAdvertisingManager1'
ADAPTER_IFACE = 'org.bluez.Adapter1'
ADVERTisement_IFACE = 'org.bluez.LEAdvertisement1'

class Advertisement(ServiceInterface):
    def __init__(self, index, adv_type):
        path = f'/org/bluez/example/advertisement{index}'
        super().__init__(ADVERTisement_IFACE)
        self.path = path
        self.adv_type = adv_type
        self.service_uuids = ['12345678-1234-5678-1234-56789abcdef0']
        self.local_name = 'BeagleBLE'
        self.manufacturer_data = {}
        self.solicit_uuids = []
        self.service_data = {}
        self.include_tx_power = True

    def get_path(self):
        return self.path

    @dbus_property
    def Type(self) -> 's':
        return self.adv_type

    @dbus_property
    def LocalName(self) -> 's':
        return self.local_name

    @dbus_property
    def ServiceUUIDs(self) -> 'as':
        return self.service_uuids

    @dbus_property
    def IncludeTxPower(self) -> 'b':
        return self.include_tx_power

    @method()
    def Release(self):
        print('Advertisement Released')


async def main():
    bus = await MessageBus(bus_type=BusType.SYSTEM).connect()

    # Get the adapter object
    introspection = await bus.introspect(BLUEZ_SERVICE, f'/org/bluez/{ADAPTER}')
    obj = bus.get_proxy_object(BLUEZ_SERVICE, f'/org/bluez/{ADAPTER}', introspection)

    adapter = obj.get_interface(ADAPTER_IFACE)
    adv_mgr = obj.get_interface(ADVERTISING_MANAGER_IFACE)

    # Register Advertisement
    adv = Advertisement(0, 'peripheral')
    bus.export(adv.get_path(), adv)
    await adv_mgr.call_register_advertisement(adv.get_path(), {})

    print("✅ Advertising started as 'BeagleBLE'")

    try:
        await asyncio.get_running_loop().create_future()  # Run forever
    except:
        pass

if __name__ == '__main__':
    asyncio.run(main())

