def gcd_lcm(a, b):
    def gcd(x, y):
        while(y):
            x, y = y, x % y
        return x

    def lcm(x, y):
        lcm = (x*y)//gcd(x, y)
        return lcm

    return gcd(a, b), lcm(a, b)
