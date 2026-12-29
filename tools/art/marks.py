"""The fan, the star and the mark of a hit: 16x16 pixels of 16 colours, all our own.

The original has 8x8 pixels for each, in the middle of these.
"""
COLOURS = [(0, 0, 0), (7, 7, 7), (7, 7, 3), (7, 0, 7), (7, 5, 0), (7, 2, 0), (5, 0, 0), (3, 3, 4), (5, 5, 6), (6, 6, 7),
           (7, 4, 5), (6, 1, 2), (3, 0, 1), (5, 3, 1), (2, 2, 3), (1, 1, 2)]
KEYS = {' ': 3, '#': 0, 'w': 1, 'y': 2, 'o': 4, 'r': 5, 'd': 6, 's': 7, 't': 8, 'u': 9, 'p': 10, 'q': 11, 'm': 12, 'b': 13}

MARKS = [
    # a fan that is open to the right
    ('                ', '                ', '                ', '      ####      ', '    ##wpwq#     ', '   #wwpwwqwq#   ', '  #qwpwwqwwq#   ', '  #wqpwqwwqw#   ',
     '  #pwqpqwqwp#   ', '   #pwqqqwp##   ', '    #mpqpm#     ', '     #mbm#      ', '      #b#       ', '       #        ', '                ', '                '),
    # a star, and the same one turned
    ('                ', '                ', '                ', '       #        ', '      #u#       ', '      #ut#      ', '   ####uts#     ', '  #uuutt#ts#    ',
     '   #sttt#uttt#  ', '    #st#ttuuu#  ', '     #tut####   ', '      #tu#      ', '       #u#      ', '        #       ', '                ', '                '),
    ('                ', '                ', '                ', '                ', '    ##    ##    ', '   #uu#  #ut#   ', '   #uut##uts#   ', '    #tuttts#    ',
     '     #t##t#     ', '     #t##t#     ', '    #uttuts#    ', '   #uts##tts#   ', '   #ts#  #ss#   ', '    ##    ##    ', '                ', '                '),
    # the mark of a hit
    ('       r        ', '  r    o    r   ', '   o   y   o    ', '   ryr oy ryr   ', '    yyoyyoyy    ', '    oywwwyo     ', '  roywwwwwyor   ', 'royywwwwwwwyyor ',
     '  roywwwwwyor   ', '    oywwwyo     ', '    yyoyyoyy    ', '   ryr oy ryr   ', '   o   y   o    ', '  r    o    r   ', '       r        ', '                '),
]
PICTURES = [[[KEYS[c] for c in row.ljust(16)] for row in mark] for mark in MARKS]
