from abc import ABC, abstractmethod
from datetime import datetime

from coretex.core.domain import Quantity, Reading


#Adapter pattern - device message into Reading obj
class MessageProcessor(ABC):

    @abstractmethod
    def to_readings(self, message: str) -> list[Reading]:
        pass


#Adapter pattern - one line can hold several values
#single value is still valid
class TextMessageProcessor(MessageProcessor):
    FIELDS = {  # noqa: RUF012
        "T": Quantity.TEMPERATURE,
        "W": Quantity.WIND_SPEED,
        "D": Quantity.WIND_DIRECTION,
}

    def __init__(self, device_id: str) -> None:
        self._device_id = device_id

    def to_readings(self, message: str) -> list[Reading]:
        timestamp = datetime.now()  #same time for all values of one line
        readings = []
        for field in message.split(";"):
            key, separator, value = field.strip().partition(":")
            quantity = self.FIELDS.get(key)
            if not separator or quantity is None:
                continue  #status
            readings.append(Reading(self._device_id, quantity, float(value), timestamp))
        return readings
