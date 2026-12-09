"""Names of the built-in gates.

Custom gates are defined with Circuit.define_gate(), or the `matrix` argument
of Circuit.add_gate().

RX/RY/RZ take an angle:
    circuit.add_gate(gates.RZ, [0], params=[math.pi / 2])
    circuit.RZ(0, math.pi / 2)
"""

I = "I"
H = "H"
X = "X"
Y = "Y"
Z = "Z"
CX = "CX"
CY = "CY"
CZ = "CZ"
RX = "RX"
RY = "RY"
RZ = "RZ"
