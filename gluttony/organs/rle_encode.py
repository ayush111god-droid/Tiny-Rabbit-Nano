def rle_encode(s):
    if not s:
        return []
    result = []
    char = s[0]
    count = 1
    for i in range(1, len(s)):
        if s[i] == char:
            count += 1
        else:
            result.append([char, count])
            char = s[i]
            count = 1
    result.append([char, count])
    return result
