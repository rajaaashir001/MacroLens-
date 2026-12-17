"""dynarray_helpers.py - tiny helpers to move between plain lists and the hand-written DynamicArray."""
from .structures import DynamicArray


def to_dynamic(items):
    return DynamicArray.from_list(items)
