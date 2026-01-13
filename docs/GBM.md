# Geometric Brownian Motion (GBM) for Market Data

## Mathematical Formulation
Geometric Brownian Motion is a continuous-time stochastic process where the logarithm of the randomly varying quantity follows a Brownian motion with drift. It is the standard model for stock price dynamics (e.g., used in Black-Scholes).

The SDE is:
$$ dS_t = \mu S_t dt + \sigma S_t dW_t $$

Where:
*   $S_t$: Stock price at time $t$
*   $\mu$: Percentage drift (expected return).
*   $\sigma$: Percentage volatility (standard deviation of returns).
*   $dW_t$: Wiener process (Brownian motion).

## Discrete Simulation
To simulate this on a computer, we use the exact solution to the SDE:
$$ S(t + \Delta t) = S(t) \times \exp\left( (\mu - \frac{\sigma^2}{2})\Delta t + \sigma \sqrt{\Delta t} Z \right) $$

*   $Z \sim \mathcal{N}(0, 1)$ is a standard normal random variable.
*   $\Delta t$ is our simulation time step.

## Implementation Details

### Parameters
*   **Drift ($\mu$)**: 0.00. We simulate a sideways market for stability in short demos.
*   **Volatility ($\sigma$)**: 0.10 to 0.30 (annualized), scaled to seconds.
*   **Time Step ($\Delta t$)**: 1 millisecond.

### Bid/Ask Spread Generation
The GBM generates a "Mid Price". To create realistic Quotes:
*   **Spread**: 0.02% to 0.05% of Mid Price.
*   **Bid**: $Mid - (Spread / 2)$
*   **Ask**: $Mid + (Spread / 2)$
*   **Sizes**: Randomized for depth.

### Trade Generation
*   Trade Price is usually At Bid or At Ask.
*   We randomly select one side for the trade to occur.
