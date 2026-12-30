# jq for SCO OpenServer 5

Most web services answer in JSON. jq reads it, picks out what you want and hands it to your shell script as plain text, so an OpenServer machine can work with a modern web service without any new software being written.

This is jq 1.8.2 (package 1.8.2a), packaged by SCO Expert and tested on OpenServer 5.0.5, 5.0.6 and 5.0.7. It needs nothing else installed.

**[Download jq 1.8.2](https://github.com/scoexpert/jq-for-SCO-OpenServer-5/releases/latest)** · [More SCO OpenServer 5 binaries](https://scoexpert.com/guides/sco-openserver-5-binaries/)

## Install

Our 1.8.2 package is updated by the commands below. If you have our jq 1.7.1, move it aside first, or the package will refuse to install:

```sh
mv /usr/local/bin/jq /usr/local/bin/jq-1.7.1
```

As root, in an empty directory on the SCO machine, download the package with [our curl](https://github.com/scoexpert/curl-for-SCO-OpenServer-5):

```sh
/usr/local/bin/curl -LO https://github.com/scoexpert/jq-for-SCO-OpenServer-5/releases/download/v1.8.2a/jq-1.8.2a-vols.tar.gz
```

Or download it on another machine and copy it over. Then, in the same directory:

```sh
gunzip -c jq-1.8.2a-vols.tar.gz | tar xf -
/etc/custom -i -z `pwd`/jq-1.8.2a-vols -p Scoexpert:JQ
/etc/custom -v strict -p Scoexpert:JQ
/usr/local/bin/jq --version
```

The third command should report 0 discrepancies, and the last one should show jq-1.8.2. If it doesn't, the reason is in `/var/adm/jq-ccs.log`.

## Use it

Put `/usr/local/bin` on your path, and make a small file to try it on:

```sh
PATH=/usr/local/bin:$PATH; export PATH

echo '[{"part":"BOLT","qty":500,"price":0.12},{"part":"HINGE","qty":40,"price":3.75}]' > parts.json
```

Lay it out so that you can read it:

```sh
jq . parts.json
```

```
[
  {
    "part": "BOLT",
    "qty": 500,
    "price": 0.12
  },
  {
    "part": "HINGE",
    "qty": 40,
    "price": 3.75
  }
]
```

Pick things out of it:

```sh
# one value, ready to use in a script
qty=`jq -r '.[0].qty' parts.json`

# only the parts that are low
jq -r '.[] | select(.qty < 100) | .part' parts.json

# a CSV file that opens in Excel
jq -r '.[] | [.part, .qty, .price] | @csv' parts.json > parts.csv
```

With curl, straight from a web service:

```sh
curl -s https://api.github.com/repos/jqlang/jq | jq -r .description
```

And the other way, to make JSON to send. jq takes care of the quotes and awkward characters:

```sh
jq -n --arg part "BOLT 3/8\"" --argjson qty 25 '{part: $part, qty: $qty}' > order.json
curl -s -H 'Content-Type: application/json' -d @order.json https://example.com/orders
```

The manual is plain text: `more /opt/K/Scoexpert/JQ/1.8.2a/share/doc/jq/jq.txt`

## What 1.8.2a corrects

Some mathematical functions were wrong in our first 1.8.2 package. Ordinary arithmetic was always right.

- `sin`, `cos` and `tan` gave the wrong sign for about a quarter of the angles above 100 radians
- `lgamma` and `gamma` were inaccurate, and stopped jq for some numbers
- `tgamma`, the Bessel functions, `fma`, `nextafter` and `nexttoward` could be wrong

The faults are in OpenServer's own maths library, so this package brings its own versions of these.

## What's new since 1.7.1

- Security fixes, 16 of them published with this version. They matter most when the JSON comes from somebody else
- Installs with `custom`, and tested on 5.0.5 and 5.0.6 as well as 5.0.7
- Dates after 2038 are right. Before, an expiry date in 2100 came out as 1901
- Dates written without separators, such as 20261225, can be read
- Numbers are shown with all their digits, as jq does on Linux
- New functions, including `trim`, `trimstr`, `skip` and `toboolean`

## Good to know

- **Colour:** on a terminal, jq colours what it shows. Set `NO_COLOR=1`, or use `-M`, for plain text. On the console of 5.0.5 it is plain to start with, because that console can't switch colour off again.
- **Accented letters** go in and out as UTF-8. If your terminal shows two odd characters for each one, use `-a` and they are written as codes such as `\u00e9`.
- **Check older scripts for `tonumber`:** it no longer accepts spaces around a number. Use `trim | tonumber`.
- **Local times** follow `TZ` the way OpenServer writes it, such as `GMT0BST`. Names such as `Europe/London` aren't known here.
- **Large files:** jq holds each JSON document in memory. A 15 MB file took about a second on our test machines. For something far larger, look up `--stream` in the manual.
- **Earlier version:** [jq 1.7.1](https://github.com/scoexpert/jq-for-SCO-OpenServer-5/releases/tag/v1.0.0) is still available.

## Remove

```sh
/etc/custom -p Scoexpert:JQ -r
```

## Tested

jq's own tests, 879 of them and its shell tests, pass on all three versions. Two parts of the shell tests had to be adapted, because OpenServer names time zones differently and its `script` command can't run a program.

## Source

The source is jq's own [jq-1.8.2.tar.gz](https://github.com/jqlang/jq/releases/download/jq-1.8.2/jq-1.8.2.tar.gz) with small changes for OpenServer, mostly to do with dates and maths. The changes, and how it was built, are in [sco](sco).

## Licence

jq is under the [MIT licence](https://github.com/jqlang/jq/blob/master/COPYING). It includes Oniguruma and decNumber, which have similar terms. They are all in the package, in `COPYING`. The corrected maths functions come from musl, under the MIT licence too: `MUSL.txt`.
