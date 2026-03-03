from collections import OrderedDict
from functools import wraps
import inspect

class Stats:
    def __init__(self):
        self.hits = 0
        self.misses = 0

    def copy(self):
        s = Stats()
        s.hits = self.hits
        s.misses = self.misses
        return s

def make_key(obj):
    if isinstance(obj, (int, str, float, bool, type(None))):
        return obj
    if isinstance(obj, dict):
        return tuple(sorted((make_key(k), make_key(v)) for k, v in obj.items()))
    if isinstance(obj, (list, tuple, set)):
        return tuple(make_key(i) for i in obj)
    raise TypeError

def lru_cache(limit):
    def decorator(func):
        cache = OrderedDict()
        stats = Stats()

        @wraps(func)
        def inner(*args, **kwargs):
            try:
                sig = inspect.signature(func).bind(*args, **kwargs)
                sig.apply_defaults()
                key = make_key(sig.arguments)
            except Exception:
                stats.misses += 1
                return func(*args, **kwargs)

            if key in cache:
                stats.hits += 1
                cache.move_to_end(key)
                return cache[key]

            result = func(*args, **kwargs)
            stats.misses += 1
            cache[key] = result
            if len(cache) > limit:
                cache.popitem(last=False)
            return result

        @wraps(func)
        def final(*args, **kwargs):
            res = inner(*args, **kwargs)
            final.stats = stats.copy()
            return res

        final.stats = stats.copy()
        return final

    return decorator
