use nemesis::NemesisError;
use std::fmt;

/// Crate-level Result type using `NemesisError`
pub type LonoResult<T> = Result<T, NemesisError>;

#[derive(Debug)]
pub enum LonoError {
    Generic(String),
    Io(std::io::Error),
}

impl std::error::Error for LonoError {
    fn source(&self) -> Option<&(dyn std::error::Error + 'static)> {
        match self {
            SSCCError::Io(err) => Some(err),
            _ => None,
        }
    }
}

impl From<LonoError> for NemesisError {
    fn from(err: SSCCError, source: &str) -> Self {
        NemesisError::new(&format!("Lono Error raised in: '{}'", source), err)
    }
}

impl fmt::Display for LonoError {
    fn fmt(&self, f: &mut fmt::Formatter<'_>) -> fmt::Result {
        match self {
            LonoError::Generic(msg) => write!(f, "{}", msg),
            LonoError::Io(err) => write!(f, "{}", err),
        }
    }
}

impl From<std::io::Error> for LonoError {
    fn from(err: std::io::Error) -> Self {
        LonoError::Io(err)
    }
}
