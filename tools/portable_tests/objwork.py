"""Random cases for src/gba/portable/gba_objwork.cpp. CheckHitPairs is in cell_hit.py."""
from arm_cpu import MASK


def regist_check_target(case):
    near = case.rng.choice(((0x200, 0x200), (0x200, 0x200), (0x10, 0x8000), (0x8000, 0xfff8)))  # also where the sign changes
    for i in range(6):
        case.fill_entity(i, near)
    case.check_list(6, case.rng.choice((0, 1, 3, 8, 16)), True)
    case.args = (case.entity(case.rng.randrange(6)),)


def random_number(case):
    case.put("randomSeed", case.rng.choice((0, 1, MASK, case.rng.getrandbits(32))))


def divide(case):
    rng = case.rng
    case.args = tuple(rng.choice((0, 1, rng.getrandbits(8), rng.getrandbits(16), rng.getrandbits(32), MASK, 1 << rng.randrange(32)))
                      for _ in range(2))


def queue_dma(case):
    rng = case.rng
    half = rng.randrange(2)
    case.put("drawBufferIndex", half * rng.choice((1, 1, 0xff)), 1)
    case.put("mdmaQueueWritePtr", case.symbols["mdmaQueue"] + half * 0x100 + rng.choice((rng.randrange(0x100), rng.randint(0xec, 0xff))))
    case.args = (rng.getrandbits(32), rng.getrandbits(32), rng.getrandbits(16))


def count_bits(case):
    case.args = (case.rng.choice((0, MASK, case.rng.getrandbits(32), 1 << case.rng.randrange(32))),)


def first_clear_bit(case):
    rng = case.rng
    case.args = (rng.choice((0, 0xffff, rng.getrandbits(16), 0xffff ^ 1 << rng.randrange(16), (1 << rng.randrange(17)) - 1)),)


def read_bit(case):
    at = case.entity(0)
    for i in range(8):
        case.put(at + 4 * i, case.rng.getrandbits(32))
    case.args = (at, case.rng.randrange(256))


TESTS = {  # routine: (generator, cases, compare the result)
    "_Z17RegistCheckTargetP9OBJ_WORK_": (regist_check_target, 800, False),
    "_Z6Randomv": (random_number, 1000, True),
    "GbaUDiv": (divide, 1500, True),
    "_Z8QueueDmamPvt": (queue_dma, 1000, False),
    "_Z9CountBitsm": (count_bits, 1000, True),
    "FindFirstClearBit": (first_clear_bit, 1000, True),
    "_Z7ReadBitPKhi": (read_bit, 1000, True),
}
