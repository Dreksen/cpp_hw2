class EnhancedList(list):
    @property
    def first(self):
        if not self:
            raise IndexError("list is empty")
        return self[0]

    @first.setter
    def first(self, value):
        if not self:
            raise IndexError("list is empty")
        self[0] = value

    @property
    def last(self):
        if not self:
            raise IndexError("list is empty")
        return self[-1]

    @last.setter
    def last(self, value):
        if not self:
            raise IndexError("list is empty")
        self[-1] = value

    @property
    def size(self):
        return len(self)

    @size.setter
    def size(self, new_size):
        # if not isinstance(new_size, int) or new_size < 0:
        #     raise ValueError("Size > 0")
        # curr_size = len(self)
        if new_size > len(self):
            self.extend([None] * (new_size - len(self)))
        elif new_size < len(self):
            del self[new_size:]
