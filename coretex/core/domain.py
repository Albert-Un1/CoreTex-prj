from abc import ABC, abstractmethod
from dataclasses import dataclass
from datetime import datetime
from enum import Enum, StrEnum


class Quantity(StrEnum):
    TEMPERATURE = "temperature"
    WIND_SPEED = "wind_speed"
    WIND_DIRECTION = "wind_direction"
    HUMIDITY = "humidity"
    PRESSURE = "pressure"

@dataclass(frozen=True)
class Reading:
    device_id: str #which device sent
    type: Quantity #what was measured
    value: float #the value
    timestamp: datetime #when it was measured

#connection status
class DeviceStatus(Enum):
    STOPPED = "STOPPED"  #added, idle
    OFFLINE = "OFFLINE"  #listening, but no reading
    ONLINE = "ONLINE"    #listening, reading arrived

#Product
class Device(ABC):
    def __init__(self, device_id: str, name: str, room: str, address: str) -> None:
        self.device_id = device_id
        self.name = name
        self.room = room
        self.address = address

    @abstractmethod
    def device_type(self) -> str:
        pass

    @abstractmethod
    def accepts(self, reading: Reading) -> bool:
        pass

#ConcreteProduct - TemperatureSensor
class TemperatureSensor(Device):
    TYPE = "TEMPERATURE_SENSOR"
    MIN_C = -55.0
    MAX_C = 125.0

    def device_type(self) -> str:
        return self.TYPE

    def accepts(self, reading: Reading) -> bool:
        return reading.type == Quantity.TEMPERATURE and self.MIN_C <= reading.value <= self.MAX_C

#ConcreteProduct - WindScout
class WindScoutStation(Device):
    TYPE = "WINDSCOUT"
    LIMITS = {  # noqa: RUF012
        Quantity.TEMPERATURE: (-55.0, 125.0),
        Quantity.WIND_SPEED: (0.0, 60.0),
        Quantity.WIND_DIRECTION: (0.0, 360.0),
    }

    def device_type(self) -> str:
        return self.TYPE

    def accepts(self, reading: Reading) -> bool:
        limits = self.LIMITS.get(reading.type)
        if limits is None:
            return False
        low, high = limits
        return low <= reading.value <= high

#Device not registered
class UnknownDeviceError(Exception):
    def __init__(self, device_id: str) -> None:
        super().__init__(f"Unknown device: {device_id}")

