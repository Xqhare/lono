use nemesis::NemesisError;
use std::fmt;

/// Crate-level Result type using `NemesisError`
pub type LonoResult<T> = Result<T, NemesisError>;

#[derive(Debug)]
pub enum LonoError {
    Generic(String),
    Io(std::io::Error),
}

pub fn new_lono_error<S>(msg: S) -> NemesisError
where
    S: AsRef<str>,
{
    NemesisError::new("Lono error", msg.as_ref())
}

#[expect(
    clippy::match_wildcard_for_single_variants,
    reason = "Cover future expansion of types"
)]
impl std::error::Error for LonoError {
    fn source(&self) -> Option<&(dyn std::error::Error + 'static)> {
        match self {
            LonoError::Io(err) => Some(err),
            _ => None,
        }
    }
}

impl From<LonoError> for NemesisError {
    fn from(err: LonoError) -> Self {
        NemesisError::new("Lono Error raised.", err)
    }
}

impl fmt::Display for LonoError {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            LonoError::Generic(msg) => write!(f, "{msg}"),
            LonoError::Io(err) => write!(f, "{err}"),
        }
    }
}

impl From<std::io::Error> for LonoError {
    fn from(err: std::io::Error) -> Self {
        LonoError::Io(err)
    }
}
