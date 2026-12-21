# Bullshit Server

A simple C++ crow-based HTTP server, used to serve [random bullshit](https://henonicks.tuxifan.net/media/take_that_california.gif) and FUNament leaderboards.

### Serving

You can serve anything in the `resources` directory.

#### NOTE: The lookup is case-insensitive, so if you have something like `resources/ReSoUrCe` and `resources/resource`, the one found first will be served.

You can also redirect requests. If someone requests, for example, `dpptgg`, which happens to be a directory, inside it, you need to put a `.redirect.hfg` file and put this in:

```hfg
/Location\ | "(string) The location to redirect to."
```

Local redirects are relative to the **directory** where the redirect config for the current request resides.

You can also put either a path relative to the `resources` location. For that you need to prefix your path with a `/`. For example, this:

```hfg
/Location\ | "/dpptgg/dpptgg.png"
```

...will redirect to `<domain>/dpptgg/dpptgg.png`, and `<domain>` can be replaced with the path to `resources`. Again, this is case-insensitive.

If no resource is found, 404 is returned.
